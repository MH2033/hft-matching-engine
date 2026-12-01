#include <gtest/gtest.h>

#include "hft/version.hpp"

TEST(Version, IsNotEmpty) {
    EXPECT_FALSE(hft::version().empty());
}
