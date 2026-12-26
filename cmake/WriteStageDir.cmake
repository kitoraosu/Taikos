# Records the directory that holds the staged runtime layout.
#
# The staging directory depends on the generator: build/bin for single-config
# generators and build/bin/<Config> for multi-config generators such as Visual
# Studio.  Writing it at build time lets the packaging scripts use the real
# location instead of guessing it.

if(NOT DEFINED STAGE_DIR OR NOT DEFINED OUT_FILE)
    message(FATAL_ERROR "WriteStageDir.cmake requires -DSTAGE_DIR=<dir> and -DOUT_FILE=<file>")
endif()

file(WRITE "${OUT_FILE}" "${STAGE_DIR}")
message(STATUS "Staged runtime layout: ${STAGE_DIR}")
