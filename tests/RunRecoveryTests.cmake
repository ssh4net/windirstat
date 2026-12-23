# Runs RecoveryTests for CTest with a new output folder on every run, which the
# test program requires.
#
# Expected -D variables:
#   TEST_EXECUTABLE - path of RecoveryTests.exe
#   TEST_VOLUME     - root of a disposable volume, such as a scratch VHD
#   OUTPUT_ROOT     - directory that receives one output folder per run

cmake_policy(VERSION 3.25)

if(NOT TEST_EXECUTABLE OR NOT TEST_VOLUME OR NOT OUTPUT_ROOT)
  message(FATAL_ERROR "RunRecoveryTests.cmake requires -DTEST_EXECUTABLE=... -DTEST_VOLUME=... -DOUTPUT_ROOT=...")
endif()

string(TIMESTAMP _stamp "%Y%m%d-%H%M%S")
string(RANDOM LENGTH 6 ALPHABET 0123456789abcdef _suffix)
file(MAKE_DIRECTORY "${OUTPUT_ROOT}")

# The program needs a trailing separator on the volume and adds \\?\ prefixes,
# which only accept backslashes.
string(REGEX REPLACE "[/\\]*$" "/" _volume "${TEST_VOLUME}")
file(TO_NATIVE_PATH "${_volume}" _volume)
file(TO_NATIVE_PATH "${OUTPUT_ROOT}/run-${_stamp}-${_suffix}" _output)

message(STATUS "Recovery fixtures: ${_volume}, output: ${_output}")
execute_process(
  COMMAND "${TEST_EXECUTABLE}" "${_volume}" "${_output}"
  RESULT_VARIABLE _result
)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "RecoveryTests failed: ${_result}")
endif()
