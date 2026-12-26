# Copies the Visual C++ runtime DLLs that ship with the repository
# (windows64req/<Config>) next to the executable, so that the packaged
# artifact runs on a machine without the Visual C++ redistributable
# installed.

if(NOT DEFINED SRC_DIR OR NOT DEFINED DST_DIR)
    message(FATAL_ERROR "CopyRedist.cmake requires -DSRC_DIR=<dir> and -DDST_DIR=<dir>")
endif()

if(NOT IS_DIRECTORY "${SRC_DIR}")
    message(STATUS "No Visual C++ runtime found in ${SRC_DIR}, skipping")
    return()
endif()

file(GLOB _redist_dlls "${SRC_DIR}/*.dll")
list(LENGTH _redist_dlls _redist_count)

if(_redist_count EQUAL 0)
    message(STATUS "No Visual C++ runtime DLLs found in ${SRC_DIR}, skipping")
    return()
endif()

foreach(_dll IN LISTS _redist_dlls)
    get_filename_component(_dll_name "${_dll}" NAME)
    file(COPY "${_dll}" DESTINATION "${DST_DIR}")
    message(STATUS "Staged ${_dll_name} -> ${DST_DIR}")
endforeach()
