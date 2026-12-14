# tests/CMakeLists.txt
add_executable(unit_tests
    ProcesorStatusTest.cpp
    MemoryTest.cpp
    ComputerTest.cpp
)

# Link with GoogleTest and production code
target_link_libraries(unit_tests
    PRIVATE
    gtest_main
    mos6502_cpp
)

# Register tests with CTest
include(GoogleTest)
gtest_discover_tests(unit_tests)
