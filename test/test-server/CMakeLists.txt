cmake_minimum_required(VERSION 3.20)

# set the project name
project(test-server)
set (CMAKE_CXX_STANDARD 11)

include(FetchContent)

# Build with Linux Arduino Emulator
FetchContent_Declare(arduino_emulator GIT_REPOSITORY "https://github.com/pschatzmann/Arduino-Emulator.git" GIT_TAG main )
FetchContent_GetProperties(arduino_emulator)
if(NOT arduino_emulator_POPULATED)
    FetchContent_Populate(arduino_emulator)
    add_subdirectory(${arduino_emulator_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/emulator)
endif()


# build sketch as executable
set_source_files_properties(test-server.ino PROPERTIES LANGUAGE CXX)
add_executable (test-server test-server.ino)

# set preprocessor defines
target_compile_definitions(arduino_emulator PUBLIC -DDEFINE_MAIN)
target_compile_definitions(test-server PUBLIC -DARDUINO -DIS_DESKTOP)

# specify libraries
target_link_libraries(test-server tiny-telnet arduino_emulator)

# automatic test: run with ctest
enable_testing()
add_test(NAME test-server COMMAND test-server)
