add_executable(RecoveryTests
  Fixtures/Recovery.cpp
  "${PROJECT_SOURCE_DIR}/windirstat/LegacyOsCompat.cpp"
  "${PROJECT_SOURCE_DIR}/windirstat/RecoveryShared.cpp"
  "${PROJECT_SOURCE_DIR}/windirstat/RecoveryNtfs.cpp"
  "${PROJECT_SOURCE_DIR}/windirstat/RecoveryExFat.cpp"
  "${PROJECT_SOURCE_DIR}/windirstat/RecoveryFat.cpp"
  "${PROJECT_SOURCE_DIR}/windirstat/res/windirstat.manifest"
)

target_include_directories(RecoveryTests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/Fixtures"
  "${PROJECT_SOURCE_DIR}/windirstat"
)

target_compile_features(RecoveryTests PRIVATE cxx_std_23)

set_target_properties(RecoveryTests PROPERTIES
  CXX_STANDARD 23
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
)

if(WINDIRSTAT_STATIC_RUNTIME)
  set_target_properties(RecoveryTests PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
  )
endif()

target_compile_definitions(RecoveryTests PRIVATE
  UNICODE
  _UNICODE
  WINVER=0x0601
  _WIN32_WINNT=0x0601
  PRODUCTION=0
)

if(MSVC)
  target_compile_options(RecoveryTests PRIVATE
    /W4
    /WX
    /utf-8
    /GR-
    /EHsc
  )
  set_source_files_properties(
    Fixtures/Recovery.cpp
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryShared.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryNtfs.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryExFat.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryFat.cpp"
    PROPERTIES COMPILE_OPTIONS "/FI${CMAKE_CURRENT_SOURCE_DIR}/Fixtures/RecoveryPch.h"
  )
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(RecoveryTests PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -fno-rtti
  )
  set_source_files_properties(
    Fixtures/Recovery.cpp
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryShared.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryNtfs.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryExFat.cpp"
    "${PROJECT_SOURCE_DIR}/windirstat/RecoveryFat.cpp"
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/Fixtures/RecoveryPch.h"
  )
endif()

# RecoveryTests creates and deletes files on a disposable volume and needs an
# elevated process, so it stays disabled until a volume is named explicitly.
add_test(NAME RecoveryTests
  COMMAND "${CMAKE_COMMAND}"
    "-DTEST_EXECUTABLE=$<TARGET_FILE:RecoveryTests>"
    "-DTEST_VOLUME=${WINDIRSTAT_RECOVERY_TEST_VOLUME}"
    "-DOUTPUT_ROOT=${CMAKE_CURRENT_BINARY_DIR}/recovery-output"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/RunRecoveryTests.cmake"
)
if(NOT WINDIRSTAT_RECOVERY_TEST_VOLUME)
  set_tests_properties(RecoveryTests PROPERTIES DISABLED TRUE)
endif()
