cmake_minimum_required(VERSION 3.25)

project(WinDirStat
  VERSION 2.10.4
  DESCRIPTION "Windows Directory Statistics"
  LANGUAGES C CXX
)

if(NOT WIN32)
  message(FATAL_ERROR "WinDirStat is a native Windows application and requires a Windows toolchain.")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Project options
option(WINDIRSTAT_PRODUCTION "Mark build as a production release (PRODUCTION=1)" OFF)
option(WINDIRSTAT_STATIC_RUNTIME "Link the static MSVC C/C++ runtime (/MT and /MTd)" ON)
option(WINDIRSTAT_USE_SYSTEM_XXHASH "Prefer an externally installed xxHash package via find_package()" ON)
option(WINDIRSTAT_BUILD_WSL_RUNNERS "Build and embed Linux WSL runner binaries (requires clang + ld.lld)" ON)
option(WINDIRSTAT_DOWNLOAD_LINUX_HEADERS "Download Alpine Linux headers if absent when building WSL runners" ON)
option(WINDIRSTAT_ENABLE_IPO "Enable interprocedural optimization (LTO) for Release builds" OFF)
set(WINDIRSTAT_LINUX_HEADERS_DIR "" CACHE PATH "Optional path to pre-downloaded Alpine Linux headers for WSL runners")
set(WINDIRSTAT_RECOVERY_TEST_VOLUME "" CACHE STRING "Root of a disposable volume for RecoveryTests, such as a scratch VHD; empty disables the test")

include(CTest)
include(GitRevision)

windirstat_get_git_metadata(
  WINDIRSTAT_GIT_COMMIT
  WINDIRSTAT_GIT_DATE
  WINDIRSTAT_GIT_COUNT
)

# Resolve xxHash:
#   1. External CMake package (e.g. via CMAKE_PREFIX_PATH pointing to E:/DVS)
#   2. Vendored source at contrib/xxhash/xxhash.{h,c}
set(WINDIRSTAT_XXHASH_EXTERNAL FALSE)
if(WINDIRSTAT_USE_SYSTEM_XXHASH)
  find_package(xxHash CONFIG QUIET)
  if(TARGET xxHash::xxhash)
    set(WINDIRSTAT_XXHASH_EXTERNAL TRUE)
    message(STATUS "WinDirStat: using external xxHash::xxhash")
  endif()
endif()

if(NOT WINDIRSTAT_XXHASH_EXTERNAL)
  set(WINDIRSTAT_XXHASH_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/contrib/xxhash/xxhash.h")
  set(WINDIRSTAT_XXHASH_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/contrib/xxhash/xxhash.c")
  if(NOT EXISTS "${WINDIRSTAT_XXHASH_HEADER}" OR NOT EXISTS "${WINDIRSTAT_XXHASH_SOURCE}")
    message(FATAL_ERROR
      "xxHash not found. Either pass -DCMAKE_PREFIX_PATH=<dir> containing xxHashConfig.cmake "
      "(e.g. E:/DVS), or place xxhash.h and xxhash.c in contrib/xxhash/."
    )
  endif()
  message(STATUS "WinDirStat: using vendored xxHash sources from contrib/xxhash")
endif()

add_subdirectory(windirstat)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
