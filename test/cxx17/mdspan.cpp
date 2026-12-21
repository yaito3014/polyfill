#include <catch2/catch.hpp>

#include <array>
#include <cstddef>
#include <type_traits>

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/mdspan.hpp>
#endif

namespace pf = yk::polyfill;

TEST_CASE("extents - deduction preserves integral-constant-like dimensions")
{
  constexpr pf::extents scalar{};
  STATIC_REQUIRE(std::is_same_v<decltype(scalar), pf::extents<std::size_t> const>);
  constexpr pf::extents shape(2, std::integral_constant<int, 3>{}, 4u);
  STATIC_REQUIRE(std::is_same_v<decltype(shape), pf::extents<std::size_t, pf::dynamic_extent, 3, pf::dynamic_extent> const>);
  STATIC_REQUIRE(shape == pf::extents<int, 2, 3, 4>());
}

TEST_CASE("layout mappings - deduce the extents type")
{
  constexpr pf::extents<int, 2, 5> shape;
  constexpr pf::layout_left::mapping left(shape);
  constexpr pf::layout_right::mapping right(shape);
  constexpr pf::layout_left_padded<>::mapping padded_left(shape, 4);
  constexpr pf::layout_right_padded<8>::mapping padded_right(shape);
  constexpr pf::layout_stride::mapping strided(shape, std::array<int, 2>{{8, 1}});
  STATIC_REQUIRE(left(1, 2) == 5 && right(1, 2) == 7);
  STATIC_REQUIRE(padded_left(1, 2) == 9 && padded_right == strided);
}
