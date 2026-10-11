cmake_minimum_required(VERSION 3.20)

# set the project name
project(test-karadio)
set (CMAKE_CXX_STANDARD 11)

include(FetchContent)

# Build with Linux Arduino Emulator
FetchContent_Declare(arduino_emulator GIT_REPOSITORY "https://github.com/pschatzmann/Arduino-Emulator.git" GIT_TAG main )
FetchContent_GetProperties(arduino_emulator)
if(NOT arduino_emulator_POPULATED)
    FetchContent_Populate(arduino_emulator)
    add_subdirectory(${arduino_emulator_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/emulator)
endif()

# Build with arduino-audio-tools (expected next to this library)
if(NOT TARGET arduino-audio-tools)
    set(ADD_ARDUINO_EMULATOR OFF)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../../arduino-audio-tools ${CMAKE_CURRENT_BINARY_DIR}/arduino-audio-tools)
endif()

# build sketch as executable
set_source_files_properties(test-karadio.ino PROPERTIES LANGUAGE CXX)
add_executable (test-karadio test-karadio.ino)

# set preprocessor defines
target_compile_definitions(arduino_emulator PUBLIC -DDEFINE_MAIN)
target_compile_definitions(test-karadio PUBLIC -DARDUINO -DIS_DESKTOP)

# specify libraries
target_link_libraries(test-karadio tiny-telnet arduino-audio-tools arduino_emulator)

# automatic test: run with ctest
enable_testing()
add_test(NAME test-karadio COMMAND test-karadio)
