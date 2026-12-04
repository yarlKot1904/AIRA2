
cmake_minimum_required(VERSION 3.20)

project(DynamicArray
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only library
add_library(DynamicArray INTERFACE)

target_include_directories(DynamicArray INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(DynamicArray INTERFACE
    cxx_std_20
)

# Example application
add_executable(ArrayExample
    examples/main.cpp
)

target_link_libraries(ArrayExample PRIVATE
    DynamicArray
)

# Compiler warnings
if(MSVC)
    target_compile_options(ArrayExample PRIVATE
        /W4
        /permissive-
        /utf-8
    )
else()
    target_compile_options(ArrayExample PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()