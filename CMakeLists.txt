cmake_minimum_required(VERSION 3.16)
project(Taikos CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)

# ============================================
# ZLIB
# ============================================

set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ZLIB_INSTALL OFF CACHE BOOL "" FORCE)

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

# Set PIC flag for shared library builds (needed for Linux .so linking)
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(libzip)

endif()


# --- SFML Submodule / FetchContent ---
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static SFML libraries" FORCE)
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

# --- BASS Audio Library ---
include_directories(include/bass)
set(BASS_ROOT "${CMAKE_SOURCE_DIR}/thirdparty/bass")

if(WIN32)
    set(BASS_LIB "${BASS_ROOT}/win_x64/bass.lib")
    set(BASS_DLL "${BASS_ROOT}/win_x64/bass.dll")
elseif(APPLE)
    set(BASS_LIB "${BASS_ROOT}/osx_universal/libbass.dylib")
    set(BASS_DLL "${BASS_ROOT}/osx_universal/libbass.dylib")
else()
    set(BASS_LIB "${BASS_ROOT}/linux_x64/libbass.so")
endif()

# --- rosu-pp Rust Library ---
set(ROSU_PP_DIR "${CMAKE_SOURCE_DIR}/thirdparty/rosu-pp-ffi")
if(WIN32)
    set(ROSU_PP_LIB "${ROSU_PP_DIR}/target/x86_64-pc-windows-msvc/release/rosu_pp_ffi.lib")
elseif(UNIX)
    set(ROSU_PP_LIB "${ROSU_PP_DIR}/target/x86_64-unknown-linux-musl/release/librosu_pp_ffi.a")
else()
    set(ROSU_PP_LIB "${ROSU_PP_DIR}/target/release/librosu_pp_ffi.a")
endif()

# --- Project Sources ---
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
    ${BASS_LIB}
    ${ROSU_PP_LIB}
    SFML::Graphics
    SFML::Window
    SFML::System
    libzip::zip
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE mfplat mfreadwrite mfuuid propsys userenv ws2_32 bcrypt ntdll)
endif()

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        INSTALL_RPATH "@executable_path"
    )
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BASS_LIB}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying BASS dylib for MacOS"
    )
elseif(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BASS_DLL}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
elseif(UNIX)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        INSTALL_RPATH "$ORIGIN"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BASS_LIB}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# Копирование ресурсов
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/arial.ttf" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/arial.ttf"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/Skins" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/Skins"
    COMMENT "Font and Skins copied (no assets folder)."
)
