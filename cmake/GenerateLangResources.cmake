# Pure CMake script to generate res/lang_combined.txt and res/LangStrings.h
# without PowerShell or makecab.exe.
#
# Expected -D variables:
#   INPUT_DIR      - directory containing lang_*.txt files (e.g. windirstat/res/langs)
#   COMBINED_OUT   - output path for lang_combined.txt
#   HEADER_OUT     - output path for LangStrings.h

cmake_policy(VERSION 3.25)

if(NOT DEFINED INPUT_DIR OR NOT DEFINED COMBINED_OUT OR NOT DEFINED HEADER_OUT)
  message(FATAL_ERROR "GenerateLangResources.cmake requires -DINPUT_DIR=... -DCOMBINED_OUT=... -DHEADER_OUT=...")
endif()

function(_write_if_changed path content)
  get_filename_component(_parent "${path}" DIRECTORY)
  file(MAKE_DIRECTORY "${_parent}")
  if(EXISTS "${path}")
    file(READ "${path}" _existing)
    if(_existing STREQUAL "${content}")
      return()
    endif()
  endif()
  file(WRITE "${path}" "${content}")
endfunction()

file(GLOB _lang_files LIST_DIRECTORIES false "${INPUT_DIR}/lang_*.txt")
list(SORT _lang_files)

set(_combined_lines "")
set(_all_keys "")

foreach(_file IN LISTS _lang_files)
  get_filename_component(_name "${_file}" NAME)
  if(NOT _name MATCHES "^lang_([a-z][a-z](-[A-Z][A-Z])?)\\.txt$")
    continue()
  endif()
  set(_lang_code "${CMAKE_MATCH_1}")

  # Read raw text and temporarily encode semicolons so CMake list operations
  # preserve literal semicolons inside translated strings.
  file(READ "${_file}" _raw)
  string(REPLACE "\r\n" "\n" _raw "${_raw}")
  string(REPLACE "\r" "\n" _raw "${_raw}")
  string(REPLACE ";" "__WDS_SEMICOLON__" _raw "${_raw}")
  string(REPLACE "\n" ";" _lines "${_raw}")

  # Drop empty lines, sort, and deduplicate
  list(FILTER _lines EXCLUDE REGEX "^$")
  list(SORT _lines)
  list(REMOVE_DUPLICATES _lines)

  list(APPEND _combined_lines "[${_lang_code}]")
  foreach(_line IN LISTS _lines)
    if(_line MATCHES "^MSI_")
      continue()
    endif()
    list(APPEND _combined_lines "${_line}")
    if(_line MATCHES "^([^=]+)=")
      list(APPEND _all_keys "${CMAKE_MATCH_1}")
    endif()
  endforeach()
endforeach()

list(SORT _all_keys)
list(REMOVE_DUPLICATES _all_keys)

string(JOIN "\n" _combined_text ${_combined_lines})
string(APPEND _combined_text "\n")
string(REPLACE "__WDS_SEMICOLON__" ";" _combined_text "${_combined_text}")

set(_header_text "#pragma once\n")
foreach(_key IN LISTS _all_keys)
  string(APPEND _header_text "constexpr std::wstring_view ${_key} = L\"${_key}\";\n")
endforeach()

_write_if_changed("${COMBINED_OUT}" "${_combined_text}")
_write_if_changed("${HEADER_OUT}" "${_header_text}")
