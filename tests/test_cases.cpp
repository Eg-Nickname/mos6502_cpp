#include "example.hpp"

#include <gtest/gtest.h>

TEST(ExampleTest, AddsTwoIntegers) {
    EXPECT_EQ(template_project::add(2, 3), 5);
}
