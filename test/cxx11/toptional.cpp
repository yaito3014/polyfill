#if YK_POLYFILL_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#include <functional>
#include <stdexcept>
#include <vector>

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/extension/toptional.hpp>
#endif

namespace pf = yk::polyfill;
namespace ext = pf::extension;

// Custom trait that considers -1 as tombstone
template<class T>
struct minus_one_traits {
  static constexpr bool is_engaged(T const& x) noexcept { return x != -1; }
  static constexpr T tombstone_value() noexcept { return T{-1}; }
};

TEST_CASE("toptional")
{
  STATIC_REQUIRE(sizeof(ext::toptional<int>) == sizeof(int));
  {
    ext::toptional<int> opt;
    CHECK(!opt.has_value());
  }
  {
    ext::toptional<int> opt = 42;
    CHECK(opt.has_value());
    CHECK(*opt == 42);
  }
  CHECK_THROWS_AS(ext::toptional<int>{0}, ext::bad_toptional_initialization);

  STATIC_REQUIRE(sizeof(ext::toptional<int*>) == sizeof(int*));
  {
    int x = 42;
    int* ptr = &x;
    ext::toptional<int*> opt = ptr;
    CHECK(opt.has_value());
    CHECK(*opt == ptr);
  }
  CHECK_THROWS_AS(ext::toptional<int*>{nullptr}, ext::bad_toptional_initialization);
}

TEST_CASE("toptional - conversion")
{
  SECTION("copy constructor")
  {
    ext::toptional<int> i = 42;
    ext::toptional<double> d = i;
    CHECK(*d == 42.0);
  }

  SECTION("move constructor")
  {
    ext::toptional<int> i = 42;
    ext::toptional<double> d = std::move(i);
    CHECK(*d == 42.0);
  }

  SECTION("copy assignment")
  {
    ext::toptional<int> i = 42;
    ext::toptional<double> d;
    d = i;
    CHECK(*d == 42.0);
  }

  SECTION("move assignment")
  {
    ext::toptional<int> i = 42;
    ext::toptional<double> d;
    d = std::move(i);
    CHECK(*d == 42.0);
  }
}

TEST_CASE("toptional - monadic operations")
{
  SECTION("and_then")
  {
    auto f = [](int x) { return ext::toptional<int>{x * 2}; };
    auto g = [](int) { return ext::toptional<int>{}; };

    ext::toptional<int> opt1 = 21;
    ext::toptional<int> opt2{};

    // Engaged toptional
    auto result1 = opt1.and_then(f);
    CHECK(result1.has_value());
    CHECK(*result1 == 42);

    // Engaged toptional returning nullopt
    auto result2 = opt1.and_then(g);
    CHECK(!result2.has_value());

    // Disengaged toptional
    auto result3 = opt2.and_then(f);
    CHECK(!result3.has_value());
  }

  SECTION("transform")
  {
    auto f = [](int x) { return x * 2; };

    ext::toptional<int> opt1 = 21;
    ext::toptional<int> opt2{};

    // Engaged toptional
    auto result1 = opt1.transform(f);
    CHECK(result1.has_value());
    CHECK(*result1 == 42);

    // Disengaged toptional
    auto result2 = opt2.transform(f);
    CHECK(!result2.has_value());

    // Transform to different type
    auto to_string = [](int x) { return x + 1; };
    auto result3 = opt1.transform(to_string);
    CHECK(result3.has_value());
    CHECK(*result3 == 22);
  }

  SECTION("or_else")
  {
    auto f = []() { return ext::toptional<int>{99}; };

    ext::toptional<int> opt1 = 42;
    ext::toptional<int> opt2{};

    // Engaged toptional
    auto result1 = opt1.or_else(f);
    CHECK(result1.has_value());
    CHECK(*result1 == 42);

    // Disengaged toptional
    auto result2 = opt2.or_else(f);
    CHECK(result2.has_value());
    CHECK(*result2 == 99);
  }

  SECTION("chaining monadic operations")
  {
    auto double_val = [](int x) { return x * 2; };
    auto safe_div = [](int x) {
      if (x == 0) return ext::toptional<int>{};
      return ext::toptional<int>{100 / x};
    };

    ext::toptional<int> opt = 5;
    auto result = opt.transform(double_val).and_then(safe_div);
    CHECK(result.has_value());
    CHECK(*result == 10);  // 5 * 2 = 10, then 100 / 10 = 10

    ext::toptional<int> opt2 = 50;
    auto result2 = opt2.transform(double_val).and_then(safe_div);
    CHECK(result2.has_value());  // 50 * 2 = 100, then 100 / 100 = 1

    ext::toptional<int> opt3{};
    auto result3 = opt3.transform(double_val).and_then(safe_div);
    CHECK(!result3.has_value());
  }
}

TEST_CASE("toptional - iterator support")
{
  SECTION("engaged toptional")
  {
    ext::toptional<int> opt = 42;

    // Range-based for loop
    int count = 0;
    for (int val : opt) {
      CHECK(val == 42);
      count++;
    }
    CHECK(count == 1);

    // Iterator access
    CHECK(opt.begin() != opt.end());
    CHECK(*opt.begin() == 42);
    CHECK(opt.end() - opt.begin() == 1);
  }

  SECTION("disengaged toptional")
  {
    ext::toptional<int> opt{};

    // Range-based for loop (should not execute)
    int count = 0;
    for (int _ : opt) {
      count++;
    }
    CHECK(count == 0);

    // Iterator access
    CHECK(opt.begin() == opt.end());
    CHECK(opt.end() - opt.begin() == 0);
  }

  SECTION("const iterator")
  {
    ext::toptional<int> const opt = 42;

    int count = 0;
    for (int val : opt) {
      CHECK(val == 42);
      count++;
    }
    CHECK(count == 1);
  }
}

TEST_CASE("toptional - assignment operations")
{
  SECTION("assign to engaged toptional")
  {
    ext::toptional<int> opt = 42;
    CHECK(opt.has_value());
    CHECK(*opt == 42);

    opt = 100;
    CHECK(opt.has_value());
    CHECK(*opt == 100);

    CHECK_THROWS_AS(opt = 0, ext::bad_toptional_initialization);
  }

  SECTION("assign to disengaged toptional")
  {
    ext::toptional<int> opt{};
    CHECK(!opt.has_value());

    opt = 42;
    CHECK(opt.has_value());
    CHECK(*opt == 42);
  }

  SECTION("assign from other toptional")
  {
    ext::toptional<int> opt1 = 42;
    ext::toptional<int> opt2 = 100;

    opt1 = opt2;
    CHECK(opt1.has_value());
    CHECK(*opt1 == 100);

    ext::toptional<int> opt3{};
    opt3 = opt2;
    CHECK(opt3.has_value());
    CHECK(*opt3 == 100);
  }
}

TEST_CASE("toptional - emplace")
{
  ext::toptional<int> opt = 42;
  CHECK(*opt == 42);

  opt.emplace(100);
  CHECK(*opt == 100);

  CHECK_THROWS_AS(opt.emplace(0), ext::bad_toptional_initialization);
}

TEST_CASE("toptional - value and value_or")
{
  SECTION("value()")
  {
    ext::toptional<int> opt = 42;
    CHECK(opt.value() == 42);

    ext::toptional<int> opt2{};
    CHECK_THROWS_AS(opt2.value(), yk::polyfill::bad_optional_access);
  }

  SECTION("value_or()")
  {
    ext::toptional<int> opt = 42;
    CHECK(opt.value_or(99) == 42);

    ext::toptional<int> opt2{};
    CHECK(opt2.value_or(99) == 99);
  }
}

TEST_CASE("toptional - reset")
{
  ext::toptional<int> opt = 42;
  CHECK(opt.has_value());

  opt.reset();
  CHECK(!opt.has_value());
}

TEST_CASE("toptional - transform with custom traits")
{
  SECTION("transform with default traits")
  {
    ext::toptional<int> opt = 5;
    auto result = opt.transform([](int x) { return x * 2; });
    CHECK(result.has_value());
    CHECK(*result == 10);

    // Result uses non_zero_traits, so 0 is tombstone
    static_assert(std::is_same<decltype(result), ext::toptional<int, ext::non_zero_traits<int>>>::value, "Default should use non_zero_traits");
  }

  SECTION("transform with custom traits")
  {
    ext::toptional<int> opt = 5;
    auto result = opt.transform<minus_one_traits<int>>([](int x) { return x * 2; });
    CHECK(result.has_value());
    CHECK(*result == 10);

    // Result uses minus_one_traits, so -1 is tombstone
    static_assert(std::is_same<decltype(result), ext::toptional<int, minus_one_traits<int>>>::value, "Should use minus_one_traits");

    // Can construct with 0 (valid value with minus_one_traits)
    ext::toptional<int, minus_one_traits<int>> zero_opt = 0;
    CHECK(zero_opt.has_value());
    CHECK(*zero_opt == 0);

    // Cannot construct with -1 (tombstone with minus_one_traits)
    CHECK_THROWS_AS((ext::toptional<int, minus_one_traits<int>>{-1}), ext::bad_toptional_initialization);
  }

  SECTION("chaining transforms with different traits")
  {
    ext::toptional<int> opt = 5;

    // First transform with default traits (0 is tombstone)
    auto step1 = opt.transform([](int x) { return x + 5; });  // 10
    CHECK(step1.has_value());
    CHECK(*step1 == 10);

    // Second transform with custom traits (-1 is tombstone)
    auto step2 = step1.transform<minus_one_traits<int>>([](int x) { return x - 5; });  // 5
    CHECK(step2.has_value());
    CHECK(*step2 == 5);

    // Third transform back to default traits
    // This should throw because the result (0) is the tombstone value for non_zero_traits
    CHECK_THROWS_AS(step2.transform([](int x) { return x - 5; }), ext::bad_toptional_initialization);
  }
}

// Non-trivial test types
namespace {

struct LifetimeTracker {
  static int constructions;
  static int destructions;
  static int copies;
  static int moves;

  static void reset() { constructions = destructions = copies = moves = 0; }

  int value;

  explicit LifetimeTracker(int v = 1) : value(v) { ++constructions; }
  ~LifetimeTracker() { ++destructions; }

  LifetimeTracker(LifetimeTracker const& other) : value(other.value)
  {
    ++constructions;
    ++copies;
  }

  LifetimeTracker(LifetimeTracker&& other) noexcept : value(other.value)
  {
    ++constructions;
    ++moves;
  }

  LifetimeTracker& operator=(LifetimeTracker const& other)
  {
    value = other.value;
    ++copies;
    return *this;
  }

  LifetimeTracker& operator=(LifetimeTracker&& other) noexcept
  {
    value = other.value;
    ++moves;
    return *this;
  }
};

int LifetimeTracker::constructions = 0;
int LifetimeTracker::destructions = 0;
int LifetimeTracker::copies = 0;
int LifetimeTracker::moves = 0;

// Custom traits for LifetimeTracker (value 0 is tombstone)
struct lifetime_tracker_traits {
  static bool is_engaged(LifetimeTracker const& x) noexcept { return x.value != 0; }
  static LifetimeTracker tombstone_value() noexcept { return LifetimeTracker{0}; }
};

struct NonTrivialWithDestructor {
  static int destructor_calls;
  int value;

  explicit NonTrivialWithDestructor(int v) : value(v) {}

  ~NonTrivialWithDestructor() { ++destructor_calls; }

  NonTrivialWithDestructor(NonTrivialWithDestructor const& other) : value(other.value) {}

  NonTrivialWithDestructor(NonTrivialWithDestructor&& other) noexcept : value(other.value) {}

  NonTrivialWithDestructor& operator=(NonTrivialWithDestructor const& other)
  {
    value = other.value;
    return *this;
  }

  NonTrivialWithDestructor& operator=(NonTrivialWithDestructor&& other) noexcept
  {
    value = other.value;
    return *this;
  }
};

int NonTrivialWithDestructor::destructor_calls = 0;

// Traits for NonTrivialWithDestructor (value -1 is tombstone)
struct non_trivial_traits {
  static bool is_engaged(NonTrivialWithDestructor const& x) noexcept { return x.value != -1; }
  static NonTrivialWithDestructor tombstone_value() noexcept { return NonTrivialWithDestructor{-1}; }
};
}  // namespace

TEST_CASE("toptional - non-trivial types with lifetime tracking")
{
  SECTION("basic construction and destruction")
  {
    LifetimeTracker::reset();

    {
      ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 42};
      CHECK(opt.has_value());
      CHECK(opt->value == 42);
      CHECK(LifetimeTracker::constructions >= 1);
    }

    // Destructor should be called when opt goes out of scope
    CHECK(LifetimeTracker::destructions >= 1);
  }

  SECTION("disengaged state does call destructor on tombstone")
  {
    LifetimeTracker::reset();

    {
      ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt;
      CHECK(!opt.has_value());
    }

    // Destructor is still called for the tombstone value in storage
    CHECK(LifetimeTracker::destructions > 0);
  }

  SECTION("copy construction")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt1{pf::in_place, 42};
    int copies_before = LifetimeTracker::copies;

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt2 = opt1;

    CHECK(opt2.has_value());
    CHECK(opt2->value == 42);
    CHECK(LifetimeTracker::copies > copies_before);
  }

  SECTION("move construction")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt1{pf::in_place, 42};
    int moves_before = LifetimeTracker::moves;

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt2 = std::move(opt1);

    CHECK(opt2.has_value());
    CHECK(opt2->value == 42);
    CHECK(LifetimeTracker::moves > moves_before);
  }

  SECTION("copy assignment")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt1{pf::in_place, 42};
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt2{pf::in_place, 99};

    int copies_before = LifetimeTracker::copies;
    opt2 = opt1;

    CHECK(opt2.has_value());
    CHECK(opt2->value == 42);
    CHECK(LifetimeTracker::copies > copies_before);
  }

  SECTION("move assignment")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt1{pf::in_place, 42};
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt2{pf::in_place, 99};

    int moves_before = LifetimeTracker::moves;
    opt2 = std::move(opt1);

    CHECK(opt2.has_value());
    CHECK(opt2->value == 42);
    CHECK(LifetimeTracker::moves > moves_before);
  }

  SECTION("emplace")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 42};
    CHECK(opt->value == 42);

    int destructions_before = LifetimeTracker::destructions;
    opt.emplace(99);

    CHECK(opt.has_value());
    CHECK(opt->value == 99);
    // Old value should be destroyed
    CHECK(LifetimeTracker::destructions > destructions_before);
  }

  SECTION("reset")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 42};
    CHECK(opt.has_value());

    int destructions_before = LifetimeTracker::destructions;
    opt.reset();

    CHECK(!opt.has_value());
    // Old value should be destroyed
    CHECK(LifetimeTracker::destructions > destructions_before);
  }

  SECTION("monadic operations preserve lifetime semantics")
  {
    LifetimeTracker::reset();

    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 5};

    auto result = opt.transform<lifetime_tracker_traits>([](LifetimeTracker const& lt) { return LifetimeTracker{lt.value * 2}; });

    CHECK(result.has_value());
    CHECK(result->value == 10);
    CHECK(LifetimeTracker::constructions > 0);
  }
}

TEST_CASE("toptional - non-trivial type with destructor side effects")
{
  SECTION("destructor called on emplace")
  {
    NonTrivialWithDestructor::destructor_calls = 0;

    ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt{pf::in_place, 42};
    CHECK(opt.has_value());
    CHECK(opt->value == 42);

    int calls_before = NonTrivialWithDestructor::destructor_calls;
    opt.emplace(99);

    CHECK(opt.has_value());
    CHECK(opt->value == 99);
    // Old value's destructor should have been called
    CHECK(NonTrivialWithDestructor::destructor_calls > calls_before);
  }

  SECTION("destructor called on reset")
  {
    NonTrivialWithDestructor::destructor_calls = 0;

    ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt{pf::in_place, 42};
    CHECK(opt.has_value());

    int calls_before = NonTrivialWithDestructor::destructor_calls;
    opt.reset();

    CHECK(!opt.has_value());
    CHECK(NonTrivialWithDestructor::destructor_calls > calls_before);
  }

  SECTION("destructor called when toptional goes out of scope")
  {
    NonTrivialWithDestructor::destructor_calls = 0;

    {
      ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt{pf::in_place, 42};
      CHECK(opt.has_value());
    }

    // Destructor should have been called
    CHECK(NonTrivialWithDestructor::destructor_calls > 0);
  }

  SECTION("move construction preserves value")
  {
    NonTrivialWithDestructor::destructor_calls = 0;

    ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt1{pf::in_place, 42};
    ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt2 = std::move(opt1);

    CHECK(opt2.has_value());
    CHECK(opt2->value == 42);
  }

  SECTION("assignment to nullopt with non-trivial type")
  {
    LifetimeTracker::reset();
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 42};

    int destructions_before = LifetimeTracker::destructions;
    opt = pf::nullopt;

    CHECK(!opt.has_value());
    CHECK(LifetimeTracker::destructions > destructions_before);
  }

  SECTION("cannot construct with tombstone value")
  {
    CHECK_THROWS_AS((ext::toptional<LifetimeTracker, lifetime_tracker_traits>{pf::in_place, 0}), ext::bad_toptional_initialization);
  }

  SECTION("disengaged to engaged assignment")
  {
    LifetimeTracker::reset();
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt1;
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt2{pf::in_place, 42};

    opt1 = opt2;
    CHECK(opt1.has_value());
    CHECK(opt1->value == 42);
  }

  SECTION("self-assignment preserves state")
  {
    LifetimeTracker::reset();
    ext::toptional<LifetimeTracker, lifetime_tracker_traits> opt{pf::in_place, 42};

    opt = opt;  // copy self-assignment
    CHECK(opt.has_value());
    CHECK(opt->value == 42);
  }
}

TEST_CASE("toptional - relational operators")
{
  SECTION("comparison between two toptionals")
  {
    ext::toptional<int> opt1 = 10;
    ext::toptional<int> opt2 = 20;
    ext::toptional<int> opt3 = 10;
    ext::toptional<int> opt4;  // disengaged

    // Equality
    CHECK(opt1 == opt3);
    CHECK(!(opt1 == opt2));
    CHECK(!(opt1 == opt4));
    CHECK(opt4 == ext::toptional<int>{});

    // Inequality
    CHECK(opt1 != opt2);
    CHECK(!(opt1 != opt3));
    CHECK(opt1 != opt4);

    // Less than
    CHECK(opt1 < opt2);
    CHECK(!(opt2 < opt1));
    CHECK(!(opt1 < opt3));
    CHECK(opt4 < opt1);  // disengaged < engaged
    CHECK(!(opt1 < opt4));

    // Less than or equal
    CHECK(opt1 <= opt2);
    CHECK(opt1 <= opt3);
    CHECK(!(opt2 <= opt1));
    CHECK(opt4 <= opt1);
    CHECK(opt4 <= ext::toptional<int>{});  // disengaged <= disengaged

    // Greater than
    CHECK(opt2 > opt1);
    CHECK(!(opt1 > opt2));
    CHECK(!(opt1 > opt3));
    CHECK(opt1 > opt4);
    CHECK(!(opt4 > opt1));

    // Greater than or equal
    CHECK(opt2 >= opt1);
    CHECK(opt1 >= opt3);
    CHECK(!(opt1 >= opt2));
    CHECK(opt1 >= opt4);
    CHECK(opt4 >= ext::toptional<int>{});  // disengaged >= disengaged
  }

  SECTION("comparison with nullopt")
  {
    ext::toptional<int> opt1 = 42;
    ext::toptional<int> opt2;

    // Equality
    CHECK(opt2 == pf::nullopt);
    CHECK(pf::nullopt == opt2);
    CHECK(!(opt1 == pf::nullopt));
    CHECK(!(pf::nullopt == opt1));

    // Inequality
    CHECK(opt1 != pf::nullopt);
    CHECK(pf::nullopt != opt1);
    CHECK(!(opt2 != pf::nullopt));
    CHECK(!(pf::nullopt != opt2));

    // Less than
    CHECK(!(opt1 < pf::nullopt));
    CHECK(pf::nullopt < opt1);
    CHECK(!(opt2 < pf::nullopt));
    CHECK(!(pf::nullopt < opt2));

    // Less than or equal
    CHECK(!(opt1 <= pf::nullopt));
    CHECK(pf::nullopt <= opt1);
    CHECK(opt2 <= pf::nullopt);
    CHECK(pf::nullopt <= opt2);

    // Greater than
    CHECK(opt1 > pf::nullopt);
    CHECK(!(pf::nullopt > opt1));
    CHECK(!(opt2 > pf::nullopt));
    CHECK(!(pf::nullopt > opt2));

    // Greater than or equal
    CHECK(opt1 >= pf::nullopt);
    CHECK(!(pf::nullopt >= opt1));
    CHECK(opt2 >= pf::nullopt);
    CHECK(pf::nullopt >= opt2);
  }

  SECTION("comparison with value")
  {
    ext::toptional<int> opt1 = 42;
    ext::toptional<int> opt2;

    // Equality
    CHECK(opt1 == 42);
    CHECK(42 == opt1);
    CHECK(!(opt1 == 10));
    CHECK(!(10 == opt1));
    CHECK(!(opt2 == 42));  // disengaged != any value
    CHECK(!(42 == opt2));

    // Inequality
    CHECK(opt1 != 10);
    CHECK(10 != opt1);
    CHECK(!(opt1 != 42));
    CHECK(!(42 != opt1));
    CHECK(opt2 != 42);  // disengaged != any value
    CHECK(42 != opt2);

    // Less than
    CHECK(opt1 < 50);
    CHECK(30 < opt1);
    CHECK(!(opt1 < 30));
    CHECK(!(50 < opt1));
    CHECK(opt2 < 42);  // disengaged < any value is true
    CHECK(!(42 < opt2));

    // Less than or equal
    CHECK(opt1 <= 42);
    CHECK(opt1 <= 50);
    CHECK(42 <= opt1);
    CHECK(30 <= opt1);
    CHECK(!(opt1 <= 30));
    CHECK(!(50 <= opt1));
    CHECK(opt2 <= 42);  // disengaged <= any value is true
    CHECK(!(42 <= opt2));

    // Greater than
    CHECK(opt1 > 30);
    CHECK(50 > opt1);
    CHECK(!(opt1 > 50));
    CHECK(!(30 > opt1));
    CHECK(!(opt2 > 42));
    CHECK(42 > opt2);  // value > disengaged is true

    // Greater than or equal
    CHECK(opt1 >= 42);
    CHECK(opt1 >= 30);
    CHECK(42 >= opt1);
    CHECK(50 >= opt1);
    CHECK(!(opt1 >= 50));
    CHECK(!(30 >= opt1));
    CHECK(!(opt2 >= 42));
    CHECK(42 >= opt2);  // value >= disengaged is true
  }

  SECTION("comparison with different traits")
  {
    ext::toptional<int> opt1 = 10;                         // uses non_zero_traits
    ext::toptional<int, minus_one_traits<int>> opt2 = 10;  // uses minus_one_traits

    // These have the same value, so they should be equal
    CHECK(opt1 == opt2);
    CHECK(!(opt1 != opt2));
    CHECK(!(opt1 < opt2));
    CHECK(opt1 <= opt2);
    CHECK(!(opt1 > opt2));
    CHECK(opt1 >= opt2);
  }

  SECTION("comparison ordering semantics")
  {
    ext::toptional<int> none1;
    ext::toptional<int> none2;
    ext::toptional<int> some1 = 10;
    ext::toptional<int> some2 = 20;

    // Two disengaged optionals are equal
    CHECK(none1 == none2);
    CHECK(!(none1 < none2));
    CHECK(!(none1 > none2));
    CHECK(none1 <= none2);
    CHECK(none1 >= none2);

    // Disengaged < Engaged
    CHECK(none1 < some1);
    CHECK(none1 <= some1);
    CHECK(!(none1 > some1));
    CHECK(!(none1 >= some1));

    // Engaged > Disengaged
    CHECK(some1 > none1);
    CHECK(some1 >= none1);
    CHECK(!(some1 < none1));
    CHECK(!(some1 <= none1));

    // Engaged values compare by value
    CHECK(some1 < some2);
    CHECK(some1 <= some2);
    CHECK(!(some1 > some2));
    CHECK(!(some1 >= some2));
  }
}

// Exception safety test types
namespace {

struct ThrowingConstructor {
  static int construction_count;
  static int destruction_count;
  static int throw_on_construction;  // Throw when construction_count reaches this value

  int value;

  explicit ThrowingConstructor(int v) : value(v)
  {
    ++construction_count;
    if (throw_on_construction > 0 && construction_count == throw_on_construction) {
      throw std::runtime_error("Construction failed");
    }
  }

  ~ThrowingConstructor() { ++destruction_count; }

  ThrowingConstructor(ThrowingConstructor const& other) : value(other.value)
  {
    ++construction_count;
    if (throw_on_construction > 0 && construction_count == throw_on_construction) {
      throw std::runtime_error("Copy construction failed");
    }
  }

  ThrowingConstructor(ThrowingConstructor&& other) noexcept : value(other.value) { ++construction_count; }

  ThrowingConstructor& operator=(ThrowingConstructor const& other)
  {
    value = other.value;
    return *this;
  }

  ThrowingConstructor& operator=(ThrowingConstructor&& other) noexcept
  {
    value = other.value;
    return *this;
  }
};

int ThrowingConstructor::construction_count = 0;
int ThrowingConstructor::destruction_count = 0;
int ThrowingConstructor::throw_on_construction = 0;

// Traits for ThrowingConstructor (value -999 is tombstone)
struct throwing_constructor_traits {
  static bool is_engaged(ThrowingConstructor const& x) noexcept { return x.value != -999; }
  static ThrowingConstructor tombstone_value() noexcept { return ThrowingConstructor{-999}; }
};

}  // namespace

TEST_CASE("toptional - emplace exception safety")
{
  SECTION("emplace throws during construction - object left in valid disengaged state")
  {
    ThrowingConstructor::construction_count = 0;
    ThrowingConstructor::destruction_count = 0;
    ThrowingConstructor::throw_on_construction = 0;

    ext::toptional<ThrowingConstructor, throwing_constructor_traits> opt{pf::in_place, 42};
    CHECK(opt.has_value());
    CHECK(opt->value == 42);

    // Reset counters and set to throw on next construction
    ThrowingConstructor::construction_count = 0;
    ThrowingConstructor::destruction_count = 0;
    ThrowingConstructor::throw_on_construction = 1;  // Throw on first construction attempt

    // emplace should throw
    CHECK_THROWS_AS(opt.emplace(100), std::runtime_error);

    // After exception, the toptional should be in a valid disengaged state (tombstone)
    CHECK(!opt.has_value());

    // Verify the old object was destroyed before attempting construction
    CHECK(ThrowingConstructor::destruction_count >= 1);

    // Should be able to emplace again successfully
    ThrowingConstructor::throw_on_construction = 0;
    opt.emplace(200);
    CHECK(opt.has_value());
    CHECK(opt->value == 200);
  }

  SECTION("emplace with initializer_list - basic functionality")
  {
    struct VectorLike {
      std::vector<int> data;
      int extra;

      VectorLike(std::initializer_list<int> il, int e) : data(il), extra(e) {}

      VectorLike(VectorLike const& other) : data(other.data), extra(other.extra) {}
      VectorLike(VectorLike&& other) noexcept : data(std::move(other.data)), extra(other.extra) {}
      VectorLike& operator=(VectorLike const&) = default;
      VectorLike& operator=(VectorLike&&) = default;
    };

    struct vector_like_traits {
      static bool is_engaged(VectorLike const& x) noexcept { return x.extra != -1; }
      static VectorLike tombstone_value() noexcept { return VectorLike{{}, -1}; }
    };

    ext::toptional<VectorLike, vector_like_traits> opt{pf::in_place, {1, 2, 3}, 10};
    CHECK(opt.has_value());
    CHECK(opt->data.size() == 3);
    CHECK(opt->extra == 10);

    // Successful emplace with initializer_list
    opt.emplace({4, 5, 6, 7}, 20);
    CHECK(opt.has_value());
    CHECK(opt->data.size() == 4);
    CHECK(opt->extra == 20);

    // Another emplace
    opt.emplace({8, 9}, 30);
    CHECK(opt.has_value());
    CHECK(opt->data.size() == 2);
    CHECK(opt->extra == 30);
  }

  SECTION("exception safety guarantee - strong exception guarantee check")
  {
    ThrowingConstructor::construction_count = 0;
    ThrowingConstructor::destruction_count = 0;
    ThrowingConstructor::throw_on_construction = 0;

    ext::toptional<ThrowingConstructor, throwing_constructor_traits> opt{pf::in_place, 42};

    // Remember the initial state
    int initial_value = opt->value;
    CHECK(initial_value == 42);

    // Set to throw
    ThrowingConstructor::throw_on_construction = 1;  // Throw on second construction (tombstone is first)
    ThrowingConstructor::construction_count = 0;

    bool exception_caught = false;
    try {
      opt.emplace(999);
    } catch (std::runtime_error&) {
      exception_caught = true;
    }

    CHECK(exception_caught);

    // The toptional should be in a valid state (disengaged with tombstone)
    CHECK(!opt.has_value());

    // Should be able to check has_value without issues
    CHECK(!opt.has_value());

    // Should be able to assign a new value
    ThrowingConstructor::throw_on_construction = 0;
    opt = ThrowingConstructor{123};
    CHECK(opt.has_value());
    CHECK(opt->value == 123);
  }

  SECTION("multiple emplace failures in sequence")
  {
    ThrowingConstructor::construction_count = 0;
    ThrowingConstructor::destruction_count = 0;
    ThrowingConstructor::throw_on_construction = 0;

    ext::toptional<ThrowingConstructor, throwing_constructor_traits> opt{pf::in_place, 10};
    CHECK(opt.has_value());

    // First failure
    ThrowingConstructor::throw_on_construction = 1;
    ThrowingConstructor::construction_count = 0;
    CHECK_THROWS_AS(opt.emplace(20), std::runtime_error);
    CHECK(!opt.has_value());

    // Second failure (starting from disengaged state)
    ThrowingConstructor::throw_on_construction = 1;
    ThrowingConstructor::construction_count = 0;
    CHECK_THROWS_AS(opt.emplace(30), std::runtime_error);
    CHECK(!opt.has_value());

    // Third failure
    ThrowingConstructor::throw_on_construction = 1;
    ThrowingConstructor::construction_count = 0;
    CHECK_THROWS_AS(opt.emplace(40), std::runtime_error);
    CHECK(!opt.has_value());

    // Finally succeed
    ThrowingConstructor::throw_on_construction = 0;
    opt.emplace(50);
    CHECK(opt.has_value());
    CHECK(opt->value == 50);
  }

  SECTION("destructor is called exactly once before new construction")
  {
    NonTrivialWithDestructor::destructor_calls = 0;

    ext::toptional<NonTrivialWithDestructor, non_trivial_traits> opt{pf::in_place, 42};
    CHECK(opt.has_value());

    int calls_before = NonTrivialWithDestructor::destructor_calls;

    // Successful emplace
    opt.emplace(99);

    // The old value's destructor should have been called exactly once
    CHECK(NonTrivialWithDestructor::destructor_calls == calls_before + 1);
    CHECK(opt.has_value());
    CHECK(opt->value == 99);
  }

  SECTION("emplace from disengaged state with exception")
  {
    ThrowingConstructor::construction_count = 0;
    ThrowingConstructor::destruction_count = 0;
    ThrowingConstructor::throw_on_construction = 0;

    ext::toptional<ThrowingConstructor, throwing_constructor_traits> opt;
    CHECK(!opt.has_value());

    // Set to throw
    ThrowingConstructor::throw_on_construction = 1;
    ThrowingConstructor::construction_count = 0;

    CHECK_THROWS_AS(opt.emplace(100), std::runtime_error);

    // Should remain disengaged
    CHECK(!opt.has_value());

    // Should be able to retry
    ThrowingConstructor::throw_on_construction = 0;
    opt.emplace(200);
    CHECK(opt.has_value());
    CHECK(opt->value == 200);
  }
}

// Since C++17, argument-dependent lookup also finds std::invoke for an F from namespace std.
TEST_CASE("toptional - monadic operations with a callable from namespace std")
{
  std::function<ext::toptional<int>(int)> const twice = [](int x) { return ext::toptional<int>{x * 2}; };
  std::function<int(int)> const plus_one = [](int x) { return x + 1; };
  std::function<ext::toptional<int>()> const fallback = [] { return ext::toptional<int>{7}; };

  ext::toptional<int> opt = 21;
  CHECK(*opt.and_then(twice) == 42);
  CHECK(*static_cast<ext::toptional<int> const&>(opt).and_then(twice) == 42);
  CHECK(*ext::toptional<int>(opt).and_then(twice) == 42);
  CHECK(*opt.transform(plus_one) == 22);
  CHECK(*static_cast<ext::toptional<int> const&>(opt).transform(plus_one) == 22);
  CHECK(*ext::toptional<int>(opt).transform(plus_one) == 22);
  CHECK(*ext::toptional<int>().or_else(fallback) == 7);
  CHECK(*static_cast<ext::toptional<int> const&>(opt).or_else(fallback) == 21);
}
