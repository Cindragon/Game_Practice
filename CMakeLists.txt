cmake_minimum_required(VERSION 3.21)
project(GameSet LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# raylib 5.5 is fetched and built together with the game (static library, no extra DLLs).
if(MSVC)
    add_compile_options(/utf-8)   # raylib's sources are UTF-8; avoids C4819 on non-English Windows
endif()

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
FetchContent_MakeAvailable(raylib)

add_executable(GameSet
    main.cpp
    Menu.cpp
    Gameset.cpp
    Snakegame.cpp
    Doodlejumpgame.cpp
    Tetrisgame.cpp
    Platform.cpp)
target_link_libraries(GameSet PRIVATE raylib)

if(WIN32)
    target_link_libraries(GameSet PRIVATE imm32)   # DisableImeForWindow
    # Release: no console window. Debug keeps it for raylib's log.
    set_target_properties(GameSet PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    if(MSVC)
        target_link_options(GameSet PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
    endif()
endif()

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
