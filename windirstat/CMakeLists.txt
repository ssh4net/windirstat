set(_gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(_gen_res_dir "${_gen_dir}/res")
set(_gen_lang_combined "${_gen_res_dir}/lang_combined.txt")
set(_gen_lang_header "${_gen_res_dir}/LangStrings.h")

file(GLOB _lang_source_files CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/res/langs/lang_*.txt"
)

add_custom_command(
  OUTPUT "${_gen_lang_combined}" "${_gen_lang_header}"
  COMMAND "${CMAKE_COMMAND}"
    "-DINPUT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/res/langs"
    "-DCOMBINED_OUT=${_gen_lang_combined}"
    "-DHEADER_OUT=${_gen_lang_header}"
    -P "${PROJECT_SOURCE_DIR}/cmake/GenerateLangResources.cmake"
  DEPENDS
    "${PROJECT_SOURCE_DIR}/cmake/GenerateLangResources.cmake"
    ${_lang_source_files}
  COMMENT "Generating uncompressed language resources and LangStrings.h"
  VERBATIM
)

add_custom_target(windirstat_lang_resources
  DEPENDS "${_gen_lang_combined}" "${_gen_lang_header}"
)

add_executable(windirstat WIN32)
add_dependencies(windirstat windirstat_lang_resources)

target_sources(windirstat PRIVATE
  Controls/ColorButton.cpp
  Controls/DrawTextCache.cpp
  Controls/ExtensionListControl.cpp
  Controls/FileDupeControl.cpp
  Controls/FilePermsControl.cpp
  Controls/FileSearchControl.cpp
  Controls/FileTopControl.cpp
  Controls/FileTreeControl.cpp
  Controls/FileWatcherControl.cpp
  Controls/FlameGraph.cpp
  Controls/HilbertMooreTreeMap.cpp
  Controls/IconHandler.cpp
  Controls/PacMan.cpp
  Controls/Sunburst.cpp
  Controls/TreeListControl.cpp
  Controls/TreeMap.cpp
  Controls/TreeMapLayout.cpp
  Controls/WdsListControl.cpp
  Controls/XYSlider.cpp
  CsvLoader.cpp
  DarkMode.cpp
  Dialogs/AboutDlg.cpp
  Dialogs/MessageBoxDlg.cpp
  Dialogs/ProgressDlg.cpp
  Dialogs/RecoveryDlg.cpp
  Dialogs/SearchDlg.cpp
  Dialogs/SelectDrivesDlg.cpp
  Filtering.cpp
  FinderBasic.cpp
  FinderMtp.cpp
  FinderNtfs.cpp
  FinderRemote.cpp
  FinderWsl.cpp
  HelpersInterface.cpp
  HelpersTasks.cpp
  Item.cpp
  Item.Extended.cpp
  ItemDupe.cpp
  ItemPerm.cpp
  ItemSearch.cpp
  ItemTop.cpp
  Layout.cpp
  LayoutPopup.cpp
  Localization.cpp
  MainFrame.cpp
  MainFrame.Commands.cpp
  Options.cpp
  Pages/PageAdvanced.cpp
  Pages/PageCleanups.cpp
  Pages/PageFileTree.cpp
  Pages/PageFiltering.cpp
  Pages/PageGeneral.cpp
  Pages/PagePermissions.cpp
  Pages/PagePrompts.cpp
  Pages/PageShared.cpp
  Pages/PageTreeMap.cpp
  Property.cpp
  RecoveryExFat.cpp
  RecoveryFat.cpp
  RecoveryNtfs.cpp
  RecoveryShared.cpp
  StorageSource.cpp
  UiAppearance.cpp
  UiControls.cpp
  UiDialogs.cpp
  UiFramework.cpp
  Views/ControlView.cpp
  Views/ExtensionView.cpp
  Views/FileTabbedView.cpp
  Views/FileTreeView.cpp
  Views/FlameGraphView.cpp
  Views/GraphView.cpp
  Views/StorageAnalyticsView.cpp
  Views/SunburstView.cpp
  Views/TreeMapView.cpp
  Views/VisualizationPane.cpp
  Views/WinDirStatPane.cpp
  WinDirStat.cpp
  WinDirStatModel.cpp
  WinDirStatModel.Actions.cpp
  windirstat.rc
  version.rc
  res/windirstat.manifest
  "${_gen_lang_header}"
)

# LegacyOsCompat.cpp is used on x86/x64 only and does not use PCH.
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _wds_arch)
if(NOT _wds_arch MATCHES "^(arm64|aarch64)$")
  target_sources(windirstat PRIVATE LegacyOsCompat.cpp)
  set_source_files_properties(LegacyOsCompat.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

# xxHash dependency
if(WINDIRSTAT_XXHASH_EXTERNAL)
  # Provide a forwarding header so pch.h's <contrib/xxhash/xxhash.h> resolves cleanly
  # without modifying upstream source files.
  set(_xxhash_shim "${_gen_dir}/contrib/xxhash/xxhash.h")
  file(MAKE_DIRECTORY "${_gen_dir}/contrib/xxhash")
  file(WRITE "${_xxhash_shim}" "#pragma once\n#include <xxhash.h>\n")
  target_link_libraries(windirstat PRIVATE xxHash::xxhash)
else()
  target_sources(windirstat PRIVATE "${WINDIRSTAT_XXHASH_SOURCE}")
  set_source_files_properties("${WINDIRSTAT_XXHASH_SOURCE}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

# Optional embedded Linux WSL runners
set(_rc_depends "${_gen_lang_combined}" "${CMAKE_CURRENT_SOURCE_DIR}/res/license.txt")
if(WINDIRSTAT_BUILD_WSL_RUNNERS)
  include(WslRunners)
  windirstat_add_wsl_runners(windirstat _wsl_runner_dir)
  target_include_directories(windirstat PRIVATE "${_wsl_runner_dir}")
  list(APPEND _rc_depends
    "${_wsl_runner_dir}/FinderWslRunner-x86_64"
    "${_wsl_runner_dir}/FinderWslRunner-aarch64"
  )
else()
  target_compile_definitions(windirstat PRIVATE WINDIRSTAT_NO_WSL_RUNNERS)
endif()

set_source_files_properties(windirstat.rc PROPERTIES
  OBJECT_DEPENDS "${_rc_depends}"
)

target_include_directories(windirstat PRIVATE
  "${_gen_dir}"
  "${_gen_res_dir}"
  "${PROJECT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/Controls"
  "${CMAKE_CURRENT_SOURCE_DIR}/Dialogs"
  "${CMAKE_CURRENT_SOURCE_DIR}/Pages"
  "${CMAKE_CURRENT_SOURCE_DIR}/Views"
  "${CMAKE_CURRENT_SOURCE_DIR}/res"
)

target_compile_features(windirstat PRIVATE
  cxx_std_23
  c_std_17
)

set_target_properties(windirstat PROPERTIES
  OUTPUT_NAME "WinDirStat"
  CXX_STANDARD 23
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  C_STANDARD 17
  C_STANDARD_REQUIRED ON
  C_EXTENSIONS OFF
)

if(WINDIRSTAT_STATIC_RUNTIME)
  set_target_properties(windirstat PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
  )
endif()

target_precompile_headers(windirstat PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/pch.h"
)

set(_production_flag 0)
if(WINDIRSTAT_PRODUCTION)
  set(_production_flag 1)
endif()

target_compile_definitions(windirstat PRIVATE
  UNICODE
  _UNICODE
  WINVER=0x0601
  _WIN32_WINNT=0x0601
  "PRODUCTION=${_production_flag}"
  "GIT_COMMIT=\"${WINDIRSTAT_GIT_COMMIT}\""
  "GIT_DATE=\"${WINDIRSTAT_GIT_DATE}\""
  "GIT_COUNT=${WINDIRSTAT_GIT_COUNT}"
  "$<$<CONFIG:Debug>:_ALLOW_RTCc_IN_STL;ACTUAL_FILEFLAGS=VS_FF_DEBUG>"
  "$<$<NOT:$<CONFIG:Debug>>:ACTUAL_FILEFLAGS=0>"
)

# Compiler and linker options
if(MSVC)
  target_compile_options(windirstat PRIVATE
    "$<$<COMPILE_LANGUAGE:C,CXX>:/W4;/WX;/utf-8;/Gy;/MP>"
    "$<$<COMPILE_LANGUAGE:CXX>:/GR-;/fp:fast;/wd4324;/wd6387;/wd4483>"
    "$<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<CONFIG:Debug>>>:/Gw;/GA;/Zc:throwingNew>"
  )

  set(_delayload_dlls
    bcrypt.dll
    comdlg32.dll
    crypt32.dll
    mpr.dll
    msimg32.dll
    oleaut32.dll
    powrprof.dll
    shlwapi.dll
    virtdisk.dll
    winhttp.dll
    xmllite.dll
  )
  set(_delayload_flags "")
  foreach(_dll IN LISTS _delayload_dlls)
    list(APPEND _delayload_flags "/DELAYLOAD:${_dll}")
  endforeach()

  target_link_options(windirstat PRIVATE
    /LARGEADDRESSAWARE
    /pdbaltpath:%_PDB%
    ${_delayload_flags}
    "$<$<CONFIG:Debug>:/NODEFAULTLIB:libcmt>"
    "$<$<NOT:$<CONFIG:Debug>>:/OPT:REF;/OPT:ICF=8;/RELEASE>"
  )
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(windirstat PRIVATE
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall;-Wextra;-Wpedantic;-Werror>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>"
  )
endif()

target_link_libraries(windirstat PRIVATE
  advapi32
  bcrypt
  comctl32
  comdlg32
  crypt32
  delayimp
  dwmapi
  gdi32
  gdiplus
  ktmw32
  mpr
  msimg32
  ntdll
  PortableDeviceGuids
  powrprof
  propsys
  shell32
  shlwapi
  user32
  uxtheme
  version
  virtdisk
  wbemuuid
  winhttp
  xmllite
)

if(WINDIRSTAT_ENABLE_IPO)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT _ipo_supported OUTPUT _ipo_error)
  if(_ipo_supported)
    set_target_properties(windirstat PROPERTIES
      INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
      INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON
    )
  else()
    message(WARNING "WinDirStat: IPO/LTO requested but not supported: ${_ipo_error}")
  endif()
endif()

include(GNUInstallDirs)
install(TARGETS windirstat
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
if(MSVC)
  install(FILES "$<TARGET_PDB_FILE:windirstat>"
    DESTINATION "${CMAKE_INSTALL_BINDIR}"
    OPTIONAL
  )
endif()
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE.md"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}"
)
