# Validates the runtime layout that was staged next to the executable.
#
# This is the build time asset validation test: it fails when the executable,
# a runtime resource or a native runtime dependency is missing from the
# staged directory, so that a broken package can never be uploaded.

if(NOT DEFINED STAGE_DIR OR NOT DEFINED EXE_NAME OR NOT DEFINED BASS_NAME)
    message(FATAL_ERROR
        "VerifyStage.cmake requires -DSTAGE_DIR=<dir>, -DEXE_NAME=<name> and -DBASS_NAME=<name>")
endif()

set(_missing "")

if(NOT IS_DIRECTORY "${STAGE_DIR}")
    message(FATAL_ERROR "The staged directory does not exist: ${STAGE_DIR}")
endif()

# The executable itself.
if(NOT EXISTS "${STAGE_DIR}/${EXE_NAME}")
    list(APPEND _missing "executable: ${EXE_NAME}")
else()
    file(SIZE "${STAGE_DIR}/${EXE_NAME}" _exe_size)
    if(_exe_size EQUAL 0)
        list(APPEND _missing "executable is empty: ${EXE_NAME}")
    endif()
endif()

# Runtime resources that the game resolves through resolve_asset_path().
set(_required_files
    "assets/arial.ttf"
    "assets/hitcircle.png"
    "assets/hitcircleover.png"
    "assets/hitsound1.ogg"
    "assets/hitsound2.ogg"
    "Skins/Default/taiko-hitnormal.ogg"
    "Skins/Default/taiko-hitclap.ogg"
    "Skins/Default/taikohitcircle.png"
    "Skins/Default/taikohitcircleoverlay.png"
)

foreach(_file IN LISTS _required_files)
    if(NOT EXISTS "${STAGE_DIR}/${_file}")
        list(APPEND _missing "runtime resource: ${_file}")
    else()
        file(SIZE "${STAGE_DIR}/${_file}" _file_size)
        if(_file_size EQUAL 0)
            list(APPEND _missing "runtime resource is empty: ${_file}")
        endif()
    endif()
endforeach()

# Native runtime dependencies that have to be staged next to the executable.
if(NOT EXISTS "${STAGE_DIR}/${BASS_NAME}")
    list(APPEND _missing "native library: ${BASS_NAME}")
endif()

if(DEFINED REDIST_NAMES AND NOT REDIST_NAMES STREQUAL "")
    foreach(_redist IN LISTS REDIST_NAMES)
        if(NOT EXISTS "${STAGE_DIR}/${_redist}")
            list(APPEND _missing "runtime library: ${_redist}")
        endif()
    endforeach()
endif()

# Songs/ is optional unless it is staged on purpose.
if(DEFINED REQUIRE_SONGS AND REQUIRE_SONGS)
    if(NOT IS_DIRECTORY "${STAGE_DIR}/Songs")
        list(APPEND _missing "song directory: Songs/")
    else()
        file(GLOB_RECURSE _songs "${STAGE_DIR}/Songs/*")
        list(LENGTH _songs _songs_count)
        if(_songs_count EQUAL 0)
            list(APPEND _missing "song directory is empty: Songs/")
        endif()
    endif()
endif()

if(_missing)
    set(_report "")
    foreach(_entry IN LISTS _missing)
        set(_report "${_report}
  - ${_entry}")
    endforeach()
    message(FATAL_ERROR "The staged runtime layout is incomplete:${_report}")
endif()

message(STATUS "Staged runtime layout is complete: ${STAGE_DIR}")
