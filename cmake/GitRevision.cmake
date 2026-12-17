# Retrieves Git commit hash, date, and commit count for Version.h macros.

function(windirstat_get_git_metadata out_commit out_date out_count)
  set(_commit "DEADBEEF")
  set(_date "0000-00-00")
  set(_count "0")

  find_package(Git QUIET)
  if(GIT_FOUND)
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" rev-parse --verify HEAD
      WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
      OUTPUT_VARIABLE _git_rev
      RESULT_VARIABLE _git_rev_rc
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(_git_rev_rc EQUAL 0 AND NOT _git_rev STREQUAL "")
      set(_commit "${_git_rev}")

      execute_process(
        COMMAND "${GIT_EXECUTABLE}" log -1 --format=%cd --date=format:%Y-%m-%d
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        OUTPUT_VARIABLE _git_date
        RESULT_VARIABLE _git_date_rc
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
      )
      if(_git_date_rc EQUAL 0 AND NOT _git_date STREQUAL "")
        set(_date "${_git_date}")
      endif()

      execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-list --count --all
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        OUTPUT_VARIABLE _git_count
        RESULT_VARIABLE _git_count_rc
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
      )
      if(_git_count_rc EQUAL 0 AND NOT _git_count STREQUAL "")
        set(_count "${_git_count}")
      endif()
    endif()
  endif()

  set(${out_commit} "${_commit}" PARENT_SCOPE)
  set(${out_date} "${_date}" PARENT_SCOPE)
  set(${out_count} "${_count}" PARENT_SCOPE)
endfunction()
