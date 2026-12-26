cmake_minimum_required(VERSION 3.16)

# The macOS deployment target has to be known before the compiler is probed,
# so it is set before project() (CMAKE_HOST_SYSTEM_NAME is available there).
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

project(Taikos CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# --- dependency build policy ------------------------------------------------
# zlib, libzip and SFML are built statically so that the only shared runtime
# dependency of a shipped artifact is BASS.  Building libzip as a shared
# library would add a second .so that has to be staged next to the
# executable and found through the runtime search path.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build dependency libraries statically" FORCE)

# Position Independent Code is required for the static libraries that end up
# inside the executable and keeps the Linux link step free of relocation
# errors.
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "" FORCE)

# ============================================
# ZLIB
# ============================================

set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZLIB_INSTALL OFF CACHE BOOL "" FORCE)

include(FetchContent)

FetchContent_Declare(zlib
    GIT_REPOSITORY https://github.com/madler/zlib.git
    GIT_TAG v1.3.1
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(zlib)

# Expose static zlib as the standard ZLIB::ZLIB target.
if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
endif()

# Let libzip's FindZLIB.cmake recognize our fetched dependency.
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR}" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY "ZLIB::ZLIB" CACHE STRING "" FORCE)
set(ZLIB_LIBRARIES "ZLIB::ZLIB")
set(ZLIB_VERSION "1.3.1")

# zlib 1.3.x always defines a shared library next to the static one.  Only the
# static library is linked, so the shared one is kept out of the build and out
# of the output directory to avoid shipping a DLL that the game never loads.
if(TARGET zlib)
    set_target_properties(zlib PROPERTIES
        EXCLUDE_FROM_ALL TRUE
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/_unused"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/_unused"
    )
endif()

# ============================================
# libzip
# ============================================

set(BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_REGRESS OFF CACHE BOOL "" FORCE)
set(BUILD_OSSFUZZ OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_DOC OFF CACHE BOOL "" FORCE)

set(LIBZIP_DO_INSTALL OFF CACHE BOOL "" FORCE)

set(ENABLE_BZIP2 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZMA OFF CACHE BOOL "" FORCE)
set(ENABLE_ZSTD OFF CACHE BOOL "" FORCE)

set(ENABLE_COMMONCRYPTO OFF CACHE BOOL "" FORCE)
set(ENABLE_GNUTLS OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_WINDOWS_CRYPTO OFF CACHE BOOL "" FORCE)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libzip/CMakeLists.txt")

    add_subdirectory(
        libzip
        "${CMAKE_BINARY_DIR}/_deps/libzip-build"
        EXCLUDE_FROM_ALL
    )

else()

    FetchContent_Declare(libzip
        GIT_REPOSITORY https://github.com/nih-at/libzip.git
        GIT_TAG v1.12.1
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(libzip)

endif()

# --- SFML Submodule / FetchContent ---
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
set(SFML_INSTALL_PKGCONFIG_FILES OFF CACHE BOOL "" FORCE)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SFML/CMakeLists.txt")
    add_subdirectory(SFML EXCLUDE_FROM_ALL SYSTEM)
else()
    include(FetchContent)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.x
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(SFML)
endif()

# ============================================
# Platform / architecture diagnostics
# ============================================

if(CMAKE_SIZEOF_VOID_P LESS 8)
    message(FATAL_ERROR
        "Taikos requires a 64-bit toolchain, but CMAKE_SIZEOF_VOID_P is ${CMAKE_SIZEOF_VOID_P}. "
        "Configure with a 64-bit generator (Visual Studio: -A x64, others: -DCMAKE_C_COMPILER ... -m64).")
endif()

set(TAIKOS_PLATFORM "unknown")
set(TAIKOS_RUST_TRIPLE "")
set(TAIKOS_APPLE_ARCHS "")
set(TAIKOS_APPLE_UNIVERSAL OFF)

if(WIN32)
    set(TAIKOS_PLATFORM "windows")
    set(TAIKOS_RUST_TRIPLE "x86_64-pc-windows-msvc")
elseif(APPLE)
    set(TAIKOS_PLATFORM "macos")
    foreach(_arch IN LISTS CMAKE_OSX_ARCHITECTURES)
        if(NOT _arch STREQUAL "x86_64" AND NOT _arch STREQUAL "arm64")
            message(FATAL_ERROR
                "Unsupported macOS architecture '${_arch}'. "
                "Supported architectures are x86_64 and arm64 "
                "(use -DCMAKE_OSX_ARCHITECTURES=\"x86_64;arm64\" for a universal build).")
        endif()
        list(APPEND TAIKOS_APPLE_ARCHS "${_arch}")
    endforeach()
    list(REMOVE_DUPLICATES TAIKOS_APPLE_ARCHS)
    list(LENGTH TAIKOS_APPLE_ARCHS _arch_count)
    list(FIND TAIKOS_APPLE_ARCHS "x86_64" _has_x86_64)
    list(FIND TAIKOS_APPLE_ARCHS "arm64" _has_arm64)
    if(_has_x86_64 GREATER -1 AND _has_arm64 GREATER -1)
        set(TAIKOS_APPLE_UNIVERSAL ON)
        set(TAIKOS_RUST_TRIPLE "universal")
    elseif(_has_x86_64 GREATER -1)
        set(TAIKOS_RUST_TRIPLE "x86_64-apple-darwin")
    elseif(_has_arm64 GREATER -1)
        set(TAIKOS_RUST_TRIPLE "aarch64-apple-darwin")
    else()
        message(FATAL_ERROR "No macOS architecture selected (CMAKE_OSX_ARCHITECTURES is empty).")
    endif()
else()
    set(TAIKOS_PLATFORM "linux")
    set(TAIKOS_RUST_TRIPLE "x86_64-unknown-linux-gnu")
endif()

message(STATUS "Taikos platform        : ${TAIKOS_PLATFORM}")
message(STATUS "Taikos architectures   : ${CMAKE_SYSTEM_PROCESSOR} (macOS: ${TAIKOS_APPLE_ARCHS})")
message(STATUS "Taikos Rust target     : ${TAIKOS_RUST_TRIPLE}")
if(APPLE)
    message(STATUS "Taikos deployment target: ${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()

# ============================================
# BASS Audio Library
# ============================================

set(TAIKOS_BASS_ROOT "${CMAKE_SOURCE_DIR}/thirdparty/bass")

if(WIN32)
    set(TAIKOS_BASS_LINK "${TAIKOS_BASS_ROOT}/win_x64/bass.lib")
    set(TAIKOS_BASS_RUNTIME "${TAIKOS_BASS_ROOT}/win_x64/bass.dll")
    set(TAIKOS_BASS_RUNTIME_NAME "bass.dll")
elseif(APPLE)
    # Universal dylib: x86_64 + arm64 (checked in the CI workflow with lipo).
    set(TAIKOS_BASS_LINK "${TAIKOS_BASS_ROOT}/osx_universal/libbass.dylib")
    set(TAIKOS_BASS_RUNTIME "${TAIKOS_BASS_LINK}")
    set(TAIKOS_BASS_RUNTIME_NAME "libbass.dylib")
else()
    set(TAIKOS_BASS_LINK "${TAIKOS_BASS_ROOT}/linux_x64/libbass.so")
    set(TAIKOS_BASS_RUNTIME "${TAIKOS_BASS_LINK}")
    set(TAIKOS_BASS_RUNTIME_NAME "libbass.so")
endif()

# ============================================
# rosu-pp Rust static library
# ============================================

set(TAIKOS_ROSU_DIR "${CMAKE_SOURCE_DIR}/thirdparty/rosu-pp-ffi")

set(TAIKOS_ROSU_CANDIDATES "")
if(WIN32)
    list(APPEND TAIKOS_ROSU_CANDIDATES
        "${TAIKOS_ROSU_DIR}/target/x86_64-pc-windows-msvc/release/rosu_pp_ffi.lib")
elseif(APPLE)
    if(TAIKOS_APPLE_UNIVERSAL)
        # A universal binary needs a universal static library.
        list(APPEND TAIKOS_ROSU_CANDIDATES
            "${TAIKOS_ROSU_DIR}/target/universal/librosu_pp_ffi.a")
    else()
        list(APPEND TAIKOS_ROSU_CANDIDATES
            "${TAIKOS_ROSU_DIR}/target/${TAIKOS_RUST_TRIPLE}/release/librosu_pp_ffi.a"
            "${TAIKOS_ROSU_DIR}/target/universal/librosu_pp_ffi.a")
    endif()
else()
    # The Rust library is built for the host GNU target: a musl static library
    # bundles the musl C runtime and cannot be linked into a glibc program
    # without mixing two C libraries.
    list(APPEND TAIKOS_ROSU_CANDIDATES
        "${TAIKOS_ROSU_DIR}/target/x86_64-unknown-linux-gnu/release/librosu_pp_ffi.a"
        "${TAIKOS_ROSU_DIR}/target/release/librosu_pp_ffi.a")
endif()

if(NOT ROSU_PP_LIB)
    foreach(_candidate IN LISTS TAIKOS_ROSU_CANDIDATES)
        if(EXISTS "${_candidate}")
            set(ROSU_PP_LIB "${_candidate}")
            break()
        endif()
    endforeach()
endif()

if(NOT ROSU_PP_LIB)
    set(_searched "")
    foreach(_candidate IN LISTS TAIKOS_ROSU_CANDIDATES)
        set(_searched "${_searched}
    ${_candidate}")
    endforeach()
    message(FATAL_ERROR
        "The rosu-pp-ffi static library was not found.
"
        "Build it before configuring CMake, for example:
"
        "    cargo build --release --target ${TAIKOS_RUST_TRIPLE} --manifest-path thirdparty/rosu-pp-ffi/Cargo.toml
"
        "Searched for:${_searched}
"
        "Or point CMake at an existing library with -DROSU_PP_LIB=<path>.")
endif()

if(NOT EXISTS "${ROSU_PP_LIB}")
    message(FATAL_ERROR "ROSU_PP_LIB does not exist: ${ROSU_PP_LIB}")
endif()

file(SIZE "${ROSU_PP_LIB}" TAIKOS_ROSU_SIZE)
if(TAIKOS_ROSU_SIZE EQUAL 0)
    message(FATAL_ERROR "The rosu-pp-ffi static library is empty: ${ROSU_PP_LIB}")
endif()

foreach(_bass IN ITEMS "${TAIKOS_BASS_LINK}" "${TAIKOS_BASS_RUNTIME}")
    if(NOT EXISTS "${_bass}")
        message(FATAL_ERROR
            "Required BASS library is missing: ${_bass}
"
            "The BASS binaries are vendored in thirdparty/bass and must be present in the checkout.")
    endif()
    file(SIZE "${_bass}" _bass_size)
    if(_bass_size EQUAL 0)
        message(FATAL_ERROR "Required BASS library is empty: ${_bass}")
    endif()
endforeach()

message(STATUS "Taikos BASS library    : ${TAIKOS_BASS_LINK}")
message(STATUS "Taikos rosu-pp library : ${ROSU_PP_LIB}")

# ============================================
# Runtime resources
# ============================================

set(TAIKOS_ASSETS_DIR "${CMAKE_SOURCE_DIR}/assets")

if(NOT IS_DIRECTORY "${TAIKOS_ASSETS_DIR}")
    message(FATAL_ERROR "Required runtime asset directory is missing: ${TAIKOS_ASSETS_DIR}")
endif()

foreach(_required_asset "arial.ttf" "hitcircle.png" "hitcircleover.png" "hitsound1.ogg" "hitsound2.ogg")
    if(NOT EXISTS "${TAIKOS_ASSETS_DIR}/${_required_asset}")
        message(FATAL_ERROR "Required runtime asset is missing: assets/${_required_asset}")
    endif()
endforeach()

option(TAIKOS_STAGE_SKINS "Copy the Skins/ directory next to the executable" ON)
option(TAIKOS_STAGE_SONGS "Copy the Songs/ directory next to the executable (user beatmap data, can be large)" OFF)

set(TAIKOS_SKINS_DIR "${CMAKE_SOURCE_DIR}/Skins")
set(TAIKOS_SONGS_DIR "${CMAKE_SOURCE_DIR}/Songs")

if(TAIKOS_STAGE_SKINS AND NOT IS_DIRECTORY "${TAIKOS_SKINS_DIR}")
    message(STATUS "Skins/ not found in the checkout, the runtime falls back to assets/")
endif()

if(TAIKOS_STAGE_SONGS AND NOT IS_DIRECTORY "${TAIKOS_SONGS_DIR}")
    message(STATUS "Songs/ not found in the checkout, the runtime creates it on demand")
endif()

# ============================================
# Project Sources
# ============================================

set(SOURCES
    src/main.cpp
    src/app/GameApp.cpp
    src/engine/audio/audio.cpp
    src/engine/animations/animations.cpp
    src/engine/animations/easing.cpp
    src/engine/beatmap/Beatmap.cpp
    src/engine/beatmap/BeatmapParser.cpp
    src/engine/beatmap/BeatmapDatabase.cpp
    src/engine/score/ScoreDatabase.cpp
    src/engine/ui/Button.cpp
    src/engine/screens/ScreenManager.cpp
    src/engine/screens/MenuIntroScreen.cpp
    src/engine/screens/SongSelectScreen.cpp
    src/engine/screens/GameplayScreen.cpp
    src/engine/screens/ResultScreen.cpp
    src/engine/screens/SettingsScreen.cpp
    src/engine/screens/UpdateMapsScreen.cpp
    src/engine/storyboard/StoryBoardJIT.cpp
    src/engine/storyboard/StoryboardRenderer.cpp
    src/engine/video/VideoPlayer.cpp
    src/engine/archive/ZipExtractor.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include/bass
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${TAIKOS_BASS_LINK}
    ${ROSU_PP_LIB}
    SFML::Graphics
    SFML::Window
    SFML::System
    libzip::zip
)

if(WIN32)
    # synchronization.lib provides the Windows 8+ synchronization API set
    # (api-ms-win-core-synch-l1-2-0): WaitOnAddress, WakeByAddressSingle and
    # WakeByAddressAll.  The Rust standard library references them, and the
    # Windows SDK does not export them from kernel32.lib any more, so without
    # this import library the link step fails with LNK2019.
    target_link_libraries(${PROJECT_NAME} PRIVATE
        mfplat mfreadwrite mfuuid propsys userenv ws2_32 bcrypt ntdll
        synchronization)
endif()

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        INSTALL_RPATH "@executable_path"
    )
elseif(UNIX)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        INSTALL_RPATH "$ORIGIN"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
endif()

# ============================================
# Post-build staging of the runtime layout
# ============================================
#
# Everything is staged next to the executable, because the runtime resolves its
# resources through get_executable_path() / resolve_asset_path() and not
# relative to the working directory.  $<TARGET_FILE_DIR:...> resolves to
# build/bin for single-config generators and to build/bin/<Config> for
# multi-config generators such as Visual Studio.

set(TAIKOS_STAGE_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")

set(TAIKOS_STAGE_COMMANDS
    COMMAND ${CMAKE_COMMAND} -E make_directory "${TAIKOS_STAGE_DIR}"
    # Complete assets/ directory (font, textures, hit sounds).
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${TAIKOS_ASSETS_DIR}" "${TAIKOS_STAGE_DIR}/assets"
    # BASS runtime library.
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TAIKOS_BASS_RUNTIME}" "${TAIKOS_STAGE_DIR}"
)

if(TAIKOS_STAGE_SKINS AND IS_DIRECTORY "${TAIKOS_SKINS_DIR}")
    list(APPEND TAIKOS_STAGE_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${TAIKOS_SKINS_DIR}" "${TAIKOS_STAGE_DIR}/Skins"
    )
endif()

if(TAIKOS_STAGE_SONGS AND IS_DIRECTORY "${TAIKOS_SONGS_DIR}")
    list(APPEND TAIKOS_STAGE_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${TAIKOS_SONGS_DIR}" "${TAIKOS_STAGE_DIR}/Songs"
    )
endif()

# The upstream repository keeps the default skin in assets/, while the runtime
# looks for the skin files below Skins/Default/.  The fallback copies make the
# staged artifact self contained (copy_if_different never overwrites a real
# skin that is already present).
list(APPEND TAIKOS_STAGE_COMMANDS
    COMMAND ${CMAKE_COMMAND} -E make_directory "${TAIKOS_STAGE_DIR}/Skins/Default"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TAIKOS_ASSETS_DIR}/hitsound1.ogg" "${TAIKOS_STAGE_DIR}/Skins/Default/taiko-hitnormal.ogg"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TAIKOS_ASSETS_DIR}/hitsound2.ogg" "${TAIKOS_STAGE_DIR}/Skins/Default/taiko-hitclap.ogg"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TAIKOS_ASSETS_DIR}/hitcircle.png" "${TAIKOS_STAGE_DIR}/Skins/Default/taikohitcircle.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TAIKOS_ASSETS_DIR}/hitcircleover.png" "${TAIKOS_STAGE_DIR}/Skins/Default/taikohitcircleoverlay.png"
)

if(WIN32)
    # Visual C++ runtime that ships with the repository.
    list(APPEND TAIKOS_STAGE_COMMANDS
        COMMAND ${CMAKE_COMMAND}
            -DSRC_DIR=${CMAKE_SOURCE_DIR}/windows64req/$<CONFIG>
            -DDST_DIR=${TAIKOS_STAGE_DIR}
            -P ${CMAKE_SOURCE_DIR}/cmake/CopyRedist.cmake
    )
endif()

# Record the staging directory so that packaging scripts do not have to guess
# the layout of the build tree.
list(APPEND TAIKOS_STAGE_COMMANDS
    COMMAND ${CMAKE_COMMAND}
        -DSTAGE_DIR=${TAIKOS_STAGE_DIR}
        -DOUT_FILE=${CMAKE_BINARY_DIR}/stage-dir.txt
        -P ${CMAKE_SOURCE_DIR}/cmake/WriteStageDir.cmake
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    ${TAIKOS_STAGE_COMMANDS}
    COMMENT "Staging Taikos runtime resources next to the executable"
    VERBATIM
)

# ============================================
# Build time validation of the staged layout
# ============================================

enable_testing()

if(WIN32)
    set(TAIKOS_REDIST_REQUIRED "msvcp140.dll;vcruntime140.dll;vcruntime140_1.dll")
else()
    set(TAIKOS_REDIST_REQUIRED "")
endif()

add_test(NAME stage_validation
    COMMAND ${CMAKE_COMMAND}
        -DSTAGE_DIR=${TAIKOS_STAGE_DIR}
        -DEXE_NAME=$<TARGET_FILE_NAME:${PROJECT_NAME}>
        -DBASS_NAME=${TAIKOS_BASS_RUNTIME_NAME}
        -DREDIST_NAMES=${TAIKOS_REDIST_REQUIRED}
        -DREQUIRE_SONGS=$<BOOL:${TAIKOS_STAGE_SONGS}>
        -P ${CMAKE_SOURCE_DIR}/cmake/VerifyStage.cmake
)
