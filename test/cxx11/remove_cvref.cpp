#include <catch2/catch.hpp>

#include <type_traits>

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/type_traits.hpp>
#endif

namespace pf = yk::polyfill;

TEST_CASE("remove_cvref")
{
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int volatile>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const volatile>::type, int>::value);

  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int volatile&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const volatile&>::type, int>::value);

  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int&&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const&&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int volatile&&>::type, int>::value);
  STATIC_REQUIRE(std::is_same<pf::remove_cvref<int const volatile&&>::type, int>::value);
}
