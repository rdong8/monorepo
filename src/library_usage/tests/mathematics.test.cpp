module;

#include <gtest/gtest.h>

module library_usage.mathematics:test;

import library_usage.mathematics;

namespace math
{
namespace
{

TEST(VectorAlgebra, DotProductIsCommutative)
{
    Vec<2> constexpr FIRST_VECTOR{2., 3.};
    Vec<2> const second_vector{4., 5.};

    EXPECT_EQ(FIRST_VECTOR.dot(second_vector), second_vector.dot(FIRST_VECTOR));
}

TEST(VectorAlgebra, ScalarDotProductIsAssociative)
{
    Vec<2> constexpr FIRST_VECTOR{2., 3.};
    Vec<2> const second_vector{4., 5.};
    auto constexpr SCALAR_MULTIPLIER = 3.0;

    EXPECT_EQ(SCALAR_MULTIPLIER * FIRST_VECTOR.dot(second_vector),
              (SCALAR_MULTIPLIER * FIRST_VECTOR).dot(second_vector));
}

} // namespace
} // namespace math
