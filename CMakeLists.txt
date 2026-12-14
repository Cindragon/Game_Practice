cmake_minimum_required(VERSION 3.21)
project(GameSet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML 2.6.x is fetched and built together with the game.
# Do not bump to SFML 3: its API differs and this code is written for SFML 2.
include(FetchContent)
# Shared SFML (DLLs), like the original Visual Studio setup: Snakegame.cpp has a global
# Snakegame object holding SFML resources, which crashes at startup with static SFML.
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(SFML)

add_executable(GameSet
    main.cpp
    Menu.cpp
    Gameset.cpp
    Snakegame.cpp
    Doodlejumpgame.cpp
    Tetrisgame3.cpp)
target_link_libraries(GameSet PRIVATE sfml-graphics sfml-audio sfml-window sfml-system)

# The games load assets by relative path, so put them next to the exe.
# High-score files are not copied: the games create them on the first new record.
foreach(dir Snakegame Doodlejumpgame Tetrisgame mainmenu)
    add_custom_command(TARGET GameSet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/${dir} $<TARGET_FILE_DIR:GameSet>/${dir})
endforeach()
foreach(file background.png segoeui.ttf)
    add_custom_command(TARGET GameSet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/${file} $<TARGET_FILE_DIR:GameSet>)
endforeach()

# Copy the SFML DLLs next to the exe.
add_custom_command(TARGET GameSet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:GameSet> $<TARGET_FILE_DIR:GameSet>
    COMMAND_EXPAND_LISTS)

# sfml-audio needs OpenAL at runtime.
if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(OPENAL_DLL ${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll)
    else()
        set(OPENAL_DLL ${sfml_SOURCE_DIR}/extlibs/bin/x86/openal32.dll)
    endif()
    add_custom_command(TARGET GameSet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${OPENAL_DLL} $<TARGET_FILE_DIR:GameSet>)
endif()
