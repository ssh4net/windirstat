# Configures building the freestanding x86_64 and aarch64 Linux WSL runner
# binaries embedded in WinDirStat's resources.

function(windirstat_add_wsl_runners target out_runner_dir)
  set(_clang_hints "")
  if(DEFINED ENV{VCINSTALLDIR})
    list(APPEND _clang_hints
      "$ENV{VCINSTALLDIR}/Tools/Llvm/x64/bin"
      "$ENV{VCINSTALLDIR}/Tools/Llvm/ARM64/bin"
      "$ENV{VCINSTALLDIR}/Tools/Llvm/bin"
    )
  endif()

  find_program(WINDIRSTAT_WSL_CLANG
    NAMES clang clang.exe
    HINTS ${_clang_hints}
    DOC "Clang compiler used to cross-compile the Linux WSL runners"
  )
  find_program(WINDIRSTAT_WSL_LLD
    NAMES ld.lld ld.lld.exe
    HINTS ${_clang_hints}
    DOC "LLD linker used to cross-compile the Linux WSL runners"
  )

  if(NOT WINDIRSTAT_WSL_CLANG OR NOT WINDIRSTAT_WSL_LLD)
    message(FATAL_ERROR
      "WINDIRSTAT_BUILD_WSL_RUNNERS=ON requires clang and ld.lld (e.g. Visual Studio's "
      "'C++ Clang Compiler for Windows' component). Set -DWINDIRSTAT_BUILD_WSL_RUNNERS=OFF "
      "to build without embedded WSL runners."
    )
  endif()

  set(_headers_dir "${WINDIRSTAT_LINUX_HEADERS_DIR}")
  if(NOT _headers_dir)
    set(_headers_dir "${PROJECT_SOURCE_DIR}/contrib/linux-headers")
  endif()
  set(_headers_stamp "${_headers_dir}/.complete")

  if(NOT EXISTS "${_headers_stamp}")
    if(WINDIRSTAT_DOWNLOAD_LINUX_HEADERS)
      find_program(_pwsh NAMES powershell.exe pwsh)
      if(NOT _pwsh)
        message(FATAL_ERROR
          "Linux headers not found at '${_headers_dir}' and PowerShell was not found to download them. "
          "Provide -DWINDIRSTAT_LINUX_HEADERS_DIR=<path> or set -DWINDIRSTAT_BUILD_WSL_RUNNERS=OFF."
        )
      endif()
      set(_headers_script "${PROJECT_SOURCE_DIR}/windirstat/Build/Download Linux Headers.ps1")
      add_custom_command(
        OUTPUT "${_headers_stamp}"
        COMMAND "${_pwsh}" -NoProfile -NonInteractive -ExecutionPolicy Bypass
          -File "${_headers_script}" -Path "${_headers_dir}"
        DEPENDS "${_headers_script}"
        COMMENT "Downloading Alpine Linux headers for WSL runners"
        VERBATIM
      )
    else()
      message(FATAL_ERROR
        "Linux headers not found at '${_headers_dir}' and WINDIRSTAT_DOWNLOAD_LINUX_HEADERS=OFF. "
        "Provide -DWINDIRSTAT_LINUX_HEADERS_DIR=<path> or set -DWINDIRSTAT_BUILD_WSL_RUNNERS=OFF."
      )
    endif()
  endif()

  set(_runner_dir "${CMAKE_CURRENT_BINARY_DIR}/wsl-runners")
  set(_runner_x64 "${_runner_dir}/FinderWslRunner-x86_64")
  set(_runner_arm64 "${_runner_dir}/FinderWslRunner-aarch64")
  set(_runner_src "${PROJECT_SOURCE_DIR}/windirstat/FinderWslRunner.cpp")
  set(_runner_proto "${PROJECT_SOURCE_DIR}/windirstat/FinderWslProtocol.h")

  set(_wsl_common_flags
    -std=c++23
    -O2
    -ffreestanding
    -nostdinc++
    -fno-exceptions
    -fno-rtti
    -fno-stack-protector
    -fno-asynchronous-unwind-tables
    -fno-unwind-tables
    -fno-pie
    -nostdlib
    -static
    -fuse-ld=lld
    -Wall
    -Wextra
    -Werror
    -Wl,--build-id=none,-z,noexecstack,-s
  )

  add_custom_command(
    OUTPUT "${_runner_x64}" "${_runner_arm64}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_runner_dir}"
    COMMAND "${WINDIRSTAT_WSL_CLANG}"
      --target=x86_64-linux-gnu
      -isystem "${_headers_dir}/x86_64"
      -idirafter "${_headers_dir}/x86_64/cpp"
      -idirafter "${_headers_dir}/x86_64/cpp/x86_64-alpine-linux-musl"
      ${_wsl_common_flags}
      -o "${_runner_x64}"
      "${_runner_src}"
    COMMAND "${WINDIRSTAT_WSL_CLANG}"
      --target=aarch64-linux-gnu
      -isystem "${_headers_dir}/aarch64"
      -idirafter "${_headers_dir}/aarch64/cpp"
      -idirafter "${_headers_dir}/aarch64/cpp/aarch64-alpine-linux-musl"
      -mno-outline-atomics
      ${_wsl_common_flags}
      -o "${_runner_arm64}"
      "${_runner_src}"
    DEPENDS
      "${_runner_src}"
      "${_runner_proto}"
      "${_headers_stamp}"
    COMMENT "Building x86_64 and aarch64 WSL runners"
    VERBATIM
  )

  add_custom_target(windirstat_wsl_runners DEPENDS "${_runner_x64}" "${_runner_arm64}")
  add_dependencies(${target} windirstat_wsl_runners)

  set(${out_runner_dir} "${_runner_dir}" PARENT_SCOPE)
endfunction()
