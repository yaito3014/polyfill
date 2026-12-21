#include <catch2/catch.hpp>

#include <array>

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/mdspan.hpp>
#endif

namespace pf = yk::polyfill;

TEST_CASE("extents - constexpr construction from std::array")
{
  using shape = pf::extents<int, pf::dynamic_extent, 3, pf::dynamic_extent>;
  constexpr shape dynamic = std::array<short, 2>{{2, 4}};
  constexpr shape full(std::array<int, 3>{{2, 3, 4}});
  STATIC_REQUIRE(dynamic == shape(2, 4));
  STATIC_REQUIRE(full == dynamic);
}

TEST_CASE("layout_stride - constexpr array input and stride observers")
{
  using shape = pf::extents<int, 3, 5>;
  constexpr pf::layout_stride::mapping<shape> mapping(shape{}, std::array<short, 2>{{8, 1}});
  constexpr auto strides = mapping.strides();
  STATIC_REQUIRE(strides[0] == 8 && strides[1] == 1);
  constexpr pf::layout_right_padded<>::mapping<shape> padded(mapping);
  constexpr auto padded_strides = padded.strides();
  STATIC_REQUIRE(padded_strides[0] == 8 && padded_strides[1] == 1);
  STATIC_REQUIRE(padded(2, 4) == 20 && padded.required_span_size() == 21);
}
