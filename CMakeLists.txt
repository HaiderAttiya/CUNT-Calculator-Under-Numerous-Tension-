cmake_minimum_required(VERSION 3.20)
project(Calculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "Calculator requires Windows (Win32 API)")
endif()

add_library(CalculatorEngine STATIC
    src/CalculatorEngine.cpp
    src/History.cpp
    src/Memory.cpp
)
target_include_directories(CalculatorEngine PUBLIC include)
target_compile_definitions(CalculatorEngine PUBLIC _USE_MATH_DEFINES NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(CalculatorEngine PRIVATE /W4 /permissive- /utf-8)

add_executable(Calculator WIN32
    src/main.cpp
    src/CalculatorWindow.cpp
)
target_link_libraries(Calculator PRIVATE CalculatorEngine)
target_compile_definitions(Calculator PRIVATE _USE_MATH_DEFINES NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_compile_options(Calculator PRIVATE /W4 /permissive- /utf-8)
set_target_properties(Calculator PROPERTIES OUTPUT_NAME "Calculator")

enable_testing()
add_executable(CalculatorTests
    tests/CalculatorTests.cpp
)
target_link_libraries(CalculatorTests PRIVATE CalculatorEngine)
target_compile_definitions(CalculatorTests PRIVATE _USE_MATH_DEFINES NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(CalculatorTests PRIVATE /W4 /permissive- /utf-8)
add_test(NAME CalculatorTests COMMAND CalculatorTests)
