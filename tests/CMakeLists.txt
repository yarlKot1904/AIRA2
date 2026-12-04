
include(FetchContent)

# Google Test dependency
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()

set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Test executable
add_executable(ArrayTests
    ArrayTests.cpp
)

target_link_libraries(ArrayTests PRIVATE
    DynamicArray
    GTest::gtest_main
)

# Compiler warnings
if(MSVC)
    target_compile_options(ArrayTests PRIVATE
        /W4
        /permissive-
        /utf-8
    )
else()
    target_compile_options(ArrayTests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Register tests from sources (avoids JSON discovery issues on Unicode Windows paths)
include(GoogleTest)

gtest_add_tests(TARGET ArrayTests)
