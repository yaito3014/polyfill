#if YK_POLYFILL_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/type_traits.hpp>
#endif

namespace pf = yk::polyfill;

TEST_CASE("is_null_pointer")
{
  STATIC_REQUIRE(pf::is_null_pointer<std::nullptr_t>::value == true);
  STATIC_REQUIRE(pf::is_null_pointer<std::nullptr_t const>::value == true);
  STATIC_REQUIRE(pf::is_null_pointer<std::nullptr_t volatile>::value == true);
  STATIC_REQUIRE(pf::is_null_pointer<std::nullptr_t const volatile>::value == true);

  STATIC_REQUIRE(pf::is_null_pointer<int>::value == false);
  STATIC_REQUIRE(pf::is_null_pointer<int*>::value == false);
}
