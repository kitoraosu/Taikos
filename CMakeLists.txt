cmake_minimum_required(VERSION 3.16)
project(Taikos CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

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
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMENT "Assets copied."
)
