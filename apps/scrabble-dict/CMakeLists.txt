cmake_minimum_required(VERSION 3.22)
project(ScrabbleDict VERSION 1.6.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

add_custom_command(OUTPUT words.txt
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${CMAKE_SOURCE_DIR}/data/enable2k.txt"
        "-DOUTPUT=${CMAKE_BINARY_DIR}/words.txt" -P "${CMAKE_SOURCE_DIR}/tools/normalize.cmake"
    DEPENDS data/enable2k.txt tools/normalize.cmake VERBATIM)
add_custom_target(words ALL DEPENDS words.txt)

add_executable(scrabble-dict app/main.cpp app/words.h)
target_compile_definitions(scrabble-dict PRIVATE SD_VERSION="${PROJECT_VERSION}")
target_compile_options(scrabble-dict PRIVATE -Wall -Wextra)
target_link_libraries(scrabble-dict PRIVATE Qt6::Widgets Qt6::GuiPrivate)

add_executable(words-test tests/words_test.cpp)
target_link_libraries(words-test PRIVATE Qt6::Core)

# The Kindle display, touch and power adapters exist only for the device build.
if(CMAKE_CROSSCOMPILING)
    add_executable(preflight app/preflight.cpp kindle/qpa/framebuffer.cpp)
    target_link_libraries(preflight PRIVATE Qt6::Gui ZLIB::ZLIB)

    add_executable(power-bridge kindle/power_bridge.c)
    set_target_properties(power-bridge PROPERTIES AUTOMOC OFF)
    target_link_libraries(power-bridge PRIVATE dl rt)

    add_executable(repaint kindle/repaint.c)
    set_target_properties(repaint PROPERTIES AUTOMOC OFF)
    target_link_libraries(repaint PRIVATE dl)

    add_library(qkindle MODULE kindle/qpa/kindle.cpp kindle/qpa/refresh_queue.cpp
        kindle/qpa/refresh_queue.h kindle/qpa/framebuffer.cpp kindle/qpa/framebuffer.h)
    target_link_libraries(qkindle PRIVATE Qt6::Core Qt6::Gui Qt6::GuiPrivate Threads::Threads ZLIB::ZLIB)
    target_link_options(qkindle PRIVATE LINKER:--no-undefined)
endif()
