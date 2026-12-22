cmake_minimum_required(VERSION 3.21)
project(GameSet LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# raylib 5.5 is fetched and built together with the game (static library, no extra DLLs).
if(MSVC)
    add_compile_options(/utf-8)   # raylib's sources are UTF-8; avoids C4819 on non-English Windows
endif()

if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)   # raylib: build for the browser (WebGL)
endif()

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e)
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

if(EMSCRIPTEN)
    # Web build: emcmake cmake -S . -B build-web  ->  build-web/index.html (+ .js .wasm .data)
    set_target_properties(GameSet PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    set(WEB_ASSETS)
    foreach(asset Snakegame Doodlejumpgame Tetrisgame mainmenu fonts background.png)
        # SHELL: keeps each flag/value pair together (CMake would de-duplicate a bare repeated flag).
        list(APPEND WEB_ASSETS "SHELL:--preload-file \"${CMAKE_SOURCE_DIR}/${asset}@/${asset}\"")
    endforeach()
    target_link_options(GameSet PRIVATE
        -sUSE_GLFW=3
        -sALLOW_MEMORY_GROWTH=1
        -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPF32   # HEAPF32: raylib's audio (miniaudio) needs it on Emscripten 4+
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        ${WEB_ASSETS})
    set_property(TARGET GameSet APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
    return()
endif()

# The games load assets by relative path, so put them next to the exe.
# High-score files are not copied: the games create them on the first new record.
foreach(dir Snakegame Doodlejumpgame Tetrisgame mainmenu fonts)
    add_custom_command(TARGET GameSet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/${dir} $<TARGET_FILE_DIR:GameSet>/${dir})
endforeach()
foreach(file background.png)
    add_custom_command(TARGET GameSet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/${file} $<TARGET_FILE_DIR:GameSet>)
endforeach()
