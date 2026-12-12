cmake_minimum_required(VERSION 3.14)
project(project_name CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Generate compile_commands.json for clangd" FORCE)

add_library(project_options INTERFACE)

target_compile_options(project_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -pedantic-errors
    $<$<CONFIG:Release>:-O3>
)

# Enable testing
include(CTest)
enable_testing()

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)

# Prevent GoogleTest from overriding compiler/linker options
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Add source code
add_subdirectory(src)
add_subdirectory(tests)

# Analyze each source translation unit
file(GLOB_RECURSE PROJECT_CLANG_TIDY_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)
file(TO_CMAKE_PATH "${PROJECT_SOURCE_DIR}" PROJECT_SOURCE_DIR_CMAKE_PATH)

add_custom_target(clang-tidy
    COMMAND "${CMAKE_COMMAND}" -E env clang-tidy
        -p "${PROJECT_BINARY_DIR}"
        "--header-filter=${PROJECT_SOURCE_DIR_CMAKE_PATH}/(src|include)/.*"
        ${PROJECT_CLANG_TIDY_SOURCES}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Running clang-tidy on project sources and included headers"
    VERBATIM
)
