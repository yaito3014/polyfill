#include <catch2/catch.hpp>

#include <array>
#include <cstddef>
#include <type_traits>

#ifdef YK_POLYFILL_TEST_MODULE
import yk.polyfill;
#else
#  include <yk/polyfill/functional.hpp>
#  include <yk/polyfill/mdspan.hpp>
#endif

namespace pf = yk::polyfill;

namespace {

using mixed = pf::extents<int, 3, pf::dynamic_extent, 0, pf::dynamic_extent>;
constexpr short dimensions[] = {3, 4, 0, 5};

struct throwing_index {
  operator int() const;
};

struct explicit_index {
  explicit operator int() const noexcept;
};

struct rvalue_index {
  constexpr operator int() const&& noexcept { return 7; }
};

}  // namespace

TEST_CASE("extents - rank zero and fully static shapes")
{
  using scalar = pf::extents<int>;
  STATIC_REQUIRE(std::is_same<pf::dextents<int, 0>, scalar>::value);
  STATIC_REQUIRE(scalar::rank() == 0);
  STATIC_REQUIRE(scalar::rank_dynamic() == 0);
  STATIC_REQUIRE(scalar() == pf::extents<unsigned>());
  STATIC_REQUIRE(scalar() != pf::extents<int, 0>());
  STATIC_REQUIRE(std::is_empty<scalar>::value);

  using fixed = pf::extents<unsigned char, 3, 0, 255>;
  STATIC_REQUIRE(std::is_empty<fixed>::value);
  STATIC_REQUIRE(fixed::rank_dynamic() == 0);
  STATIC_REQUIRE(fixed().extent(2) == 255);
  STATIC_REQUIRE(fixed(3, 0, 255) == fixed());
  STATIC_REQUIRE(fixed(pf::span<int, 0>()) == fixed());
  std::array<int, 0> empty{};
  CHECK(fixed(empty) == fixed());
}

TEST_CASE("extents - only dynamic dimensions occupy storage")
{
  STATIC_REQUIRE(std::is_same<mixed::index_type, int>::value);
  STATIC_REQUIRE(std::is_same<mixed::size_type, unsigned>::value);
  STATIC_REQUIRE(std::is_same<mixed::rank_type, std::size_t>::value);
  STATIC_REQUIRE(std::is_trivially_copyable<mixed>::value);
  STATIC_REQUIRE(sizeof(mixed) == 2 * sizeof(int));
  STATIC_REQUIRE(mixed::rank() == 4);
  STATIC_REQUIRE(mixed::rank_dynamic() == 2);
  STATIC_REQUIRE(mixed::static_extent(0) == 3);
  STATIC_REQUIRE(mixed::static_extent(1) == pf::dynamic_extent);
  STATIC_REQUIRE(mixed::static_extent(2) == 0);
  STATIC_REQUIRE(mixed::static_extent(3) == pf::dynamic_extent);
  STATIC_REQUIRE(mixed() == mixed(0, 0));
  constexpr mixed shape(4, 5);
  STATIC_REQUIRE(shape.extent(0) == 3);
  STATIC_REQUIRE(shape.extent(1) == 4);
  STATIC_REQUIRE(shape.extent(2) == 0);
  STATIC_REQUIRE(shape.extent(3) == 5);
  STATIC_REQUIRE(shape == mixed(3, 4, 0, 5));
  STATIC_REQUIRE(shape != mixed(4, 6));
  STATIC_REQUIRE(noexcept(mixed::rank()) && noexcept(mixed::rank_dynamic()));
  STATIC_REQUIRE(noexcept(mixed::static_extent(1)) && noexcept(shape.extent(1)));
  STATIC_REQUIRE(noexcept(shape == shape) && noexcept(shape != shape));
  STATIC_REQUIRE(std::is_nothrow_default_constructible<mixed>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<mixed, int, int>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, int, int, int>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, throwing_index, int>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, int, explicit_index>::value);
  STATIC_REQUIRE(mixed(rvalue_index(), 2).extent(1) == 7);
  STATIC_REQUIRE(!std::is_convertible<int, pf::dextents<int, 1>>::value);
}

TEST_CASE("dextents - high ranks fit the default constexpr recursion depth")
{
  using shape = pf::dextents<int, 513>;
  STATIC_REQUIRE(shape::rank_dynamic() == 513);
  STATIC_REQUIRE(shape().extent(512) == 0);
  STATIC_REQUIRE(shape() == shape());
  STATIC_REQUIRE(std::is_convertible<shape, pf::dextents<unsigned, 513>>::value);
}

TEST_CASE("extents - fixed-size ranges accept dynamic or full dimensions")
{
  constexpr mixed shape(pf::span<short const, 4>{dimensions});
  STATIC_REQUIRE(shape == mixed(4, 5));
  STATIC_REQUIRE(std::is_convertible<pf::span<short, 2>, mixed>::value);
  STATIC_REQUIRE(!std::is_convertible<pf::span<short, 4>, mixed>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, pf::span<int>>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, pf::span<int, 3>>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, pf::span<rvalue_index, 2>>::value);
  STATIC_REQUIRE(std::is_convertible<std::array<short, 2>, mixed>::value);
  STATIC_REQUIRE(!std::is_convertible<std::array<short, 4>, mixed>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, std::array<int, 1>>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, std::array<throwing_index, 2>>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<mixed, std::array<int, 4> const&>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<mixed, pf::span<int, 4>>::value);
  short dynamic[] = {4, 5};
  mixed from_span = pf::span<short, 2>(dynamic);
  mixed from_array = std::array<short, 2>{{4, 5}};
  CHECK(from_span == shape);
  CHECK(from_array == shape);
  CHECK(mixed(std::array<int, 4>{{3, 4, 0, 5}}) == shape);
}

TEST_CASE("extents - conversions preserve each dimension")
{
  using dynamic = pf::dextents<unsigned, 4>;
  STATIC_REQUIRE(std::is_same<dynamic, pf::extents<unsigned, pf::dynamic_extent, pf::dynamic_extent, pf::dynamic_extent, pf::dynamic_extent>>::value);
  STATIC_REQUIRE(std::is_convertible<mixed, dynamic>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<mixed, dynamic>::value);
  STATIC_REQUIRE(!std::is_convertible<dynamic, mixed>::value);
  STATIC_REQUIRE(!std::is_convertible<pf::dextents<unsigned, 4>, pf::dextents<int, 4>>::value);
  STATIC_REQUIRE(!std::is_convertible<pf::dextents<int, 4>, mixed>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, pf::extents<int, 2, 4, 0, 5>>::value);
  STATIC_REQUIRE(!std::is_constructible<mixed, pf::dextents<int, 3>>::value);
  constexpr dynamic all = mixed(4, 5);
  STATIC_REQUIRE(all == mixed(4, 5));
  STATIC_REQUIRE(mixed(all) == all);
  STATIC_REQUIRE(mixed(pf::extents<int, 3, 4, 0, 5>()) == all);
  STATIC_REQUIRE(all != pf::extents<int, 3, 4, 1, 5>());
}

namespace {

template<class M, class = void>
struct has_stride : std::false_type {};

template<class M>
struct has_stride<M, pf::void_t<decltype(M().stride(0))>> : std::true_type {};

template<class Layout>
void check_mapping()
{
  using shape = pf::extents<int, 2, pf::dynamic_extent>;
  using mapping = typename Layout::template mapping<shape>;
  STATIC_REQUIRE(std::is_trivially_default_constructible<Layout>::value);
  STATIC_REQUIRE(std::is_trivially_copyable<mapping>::value);
  STATIC_REQUIRE(std::is_same<typename mapping::layout_type, Layout>::value);
  STATIC_REQUIRE(std::is_same<typename mapping::extents_type, shape>::value);
  STATIC_REQUIRE(std::is_same<typename mapping::index_type, int>::value);
  STATIC_REQUIRE(std::is_same<typename mapping::size_type, unsigned>::value);
  STATIC_REQUIRE(std::is_same<typename mapping::rank_type, std::size_t>::value);
  STATIC_REQUIRE(mapping::is_always_unique() && mapping::is_always_strided());
  STATIC_REQUIRE(mapping::is_unique() && mapping::is_strided());
  STATIC_REQUIRE(pf::is_invocable<mapping, int, rvalue_index>::value);
  STATIC_REQUIRE_FALSE(pf::is_invocable<mapping, throwing_index, int>::value);
  STATIC_REQUIRE_FALSE(pf::is_invocable<mapping, int, explicit_index>::value);
  STATIC_REQUIRE_FALSE(pf::is_invocable<mapping, int>::value);
  STATIC_REQUIRE_FALSE(pf::is_invocable<mapping, int, int, int>::value);
  constexpr mapping empty{};
  STATIC_REQUIRE(empty.extents() == shape(0));
  STATIC_REQUIRE(empty.required_span_size() == 0);
  STATIC_REQUIRE(noexcept(mapping()) && noexcept(empty.extents()) && noexcept(empty.required_span_size()));
  STATIC_REQUIRE(noexcept(empty(0, 0)) && noexcept(empty.stride(0)) && noexcept(empty.is_exhaustive()));
  using scalar = typename Layout::template mapping<pf::extents<int>>;
  STATIC_REQUIRE(scalar()() == 0);
  STATIC_REQUIRE(scalar().required_span_size() == 1);
  STATIC_REQUIRE(scalar::is_always_exhaustive() && scalar().is_exhaustive());
  STATIC_REQUIRE(scalar() == scalar());
  STATIC_REQUIRE(pf::layout_stride::mapping<pf::extents<int>>() == scalar());
}

constexpr short permuted[] = {3, 1, 6};
constexpr int spaced[] = {4, 1, 10};
constexpr int singleton[] = {1, 5};

struct shifted_mapping : pf::layout_right::mapping<pf::extents<int, 2, 3>> {
  constexpr int operator()(int i, int j) const noexcept { return 1 + i * 3 + j; }
  constexpr int required_span_size() const noexcept { return 7; }
  static constexpr bool is_always_exhaustive() noexcept { return false; }
  static constexpr bool is_exhaustive() noexcept { return false; }
  constexpr bool operator==(shifted_mapping const&) const noexcept { return true; }
#if __cpp_impl_three_way_comparison < 201907L
  constexpr bool operator!=(shifted_mapping const&) const noexcept { return false; }
#endif
};

struct nonunique_mapping : shifted_mapping {
  static constexpr bool is_always_unique() noexcept { return false; }
};

}  // namespace

TEST_CASE("layout mappings - common requirements and rank zero")
{
  check_mapping<pf::layout_left>();
  check_mapping<pf::layout_right>();
  check_mapping<pf::layout_stride>();
  check_mapping<pf::layout_left_padded<4>>();
  check_mapping<pf::layout_right_padded<>>();
  STATIC_REQUIRE_FALSE(has_stride<pf::layout_left::mapping<pf::extents<int>>>::value);
  STATIC_REQUIRE_FALSE(has_stride<pf::layout_right::mapping<pf::extents<int>>>::value);
}

TEST_CASE("layout_left and layout_right - fastest dimension and conversion")
{
  using shape = pf::extents<int, 2, pf::dynamic_extent, 4>;
  using left = pf::layout_left::mapping<shape>;
  using right = pf::layout_right::mapping<shape>;
  constexpr left l = shape(8);
  constexpr right r = shape(8);
  STATIC_REQUIRE(l.stride(0) == 1 && l.stride(1) == 2 && l.stride(2) == 16);
  STATIC_REQUIRE(r.stride(0) == 32 && r.stride(1) == 4 && r.stride(2) == 1);
  STATIC_REQUIRE(l(1, rvalue_index{}, 2) == 47);
  STATIC_REQUIRE(r(1, rvalue_index{}, 2) == 62);
  STATIC_REQUIRE(l.required_span_size() == 64 && r.required_span_size() == 64);
  STATIC_REQUIRE(left::is_always_exhaustive() && right::is_exhaustive());
  STATIC_REQUIRE_FALSE(std::is_constructible<left, right>::value);
  using fixed = pf::layout_left::mapping<pf::extents<int, 2, 8, 4>>;
  STATIC_REQUIRE(std::is_convertible<fixed, left>::value);
  STATIC_REQUIRE_FALSE(std::is_convertible<left, fixed>::value);
  STATIC_REQUIRE(noexcept(fixed(l)));
  STATIC_REQUIRE(fixed(l) == l);
  STATIC_REQUIRE(fixed() != left(shape(7)));
  using vector = pf::layout_right::mapping<pf::dextents<int, 1>>;
  constexpr vector v = pf::layout_left::mapping<pf::extents<int, 4>>();
  STATIC_REQUIRE(v(3) == 3 && v.stride(0) == 1);
  STATIC_REQUIRE(pf::layout_right::mapping<pf::extents<int, 65536, 65536, 0>>().required_span_size() == 0);
}

TEST_CASE("layout_stride - default, permuted and gapped strides")
{
  using shape = pf::extents<int, 2, 3, 4>;
  using mapping = pf::layout_stride::mapping<shape>;
  constexpr mapping standard{};
  STATIC_REQUIRE(standard == pf::layout_right::mapping<shape>());
  STATIC_REQUIRE(pf::layout_left::mapping<shape>() != standard);
  STATIC_REQUIRE(standard.stride(0) == 12 && standard.stride(1) == 4 && standard.stride(2) == 1);
  constexpr mapping packed(shape{}, pf::span<short const, 3>(permuted));
  STATIC_REQUIRE(packed.is_exhaustive() && !mapping::is_always_exhaustive());
  STATIC_REQUIRE(packed(1, 2, 2) == 17 && packed.required_span_size() == 24);
  constexpr mapping gaps(shape{}, pf::span<int const, 3>(spaced));
  STATIC_REQUIRE_FALSE(gaps.is_exhaustive());
  STATIC_REQUIRE(gaps(1, 2, 2) == 26 && gaps.required_span_size() == 37);
  STATIC_REQUIRE(packed != gaps);
  constexpr pf::layout_stride::mapping<pf::dextents<long, 3>> wider = gaps;
  STATIC_REQUIRE(wider == gaps);
  STATIC_REQUIRE_FALSE(std::is_convertible<decltype(wider), mapping>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<mapping, shape, std::array<int, 2>>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<mapping, shape, pf::span<throwing_index, 3>>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<mapping, shape, std::array<explicit_index, 3>>::value);
  constexpr auto strides = gaps.strides();
  CHECK(strides[0] == 4);
  CHECK(strides[1] == 1);
  CHECK(strides[2] == 10);
  CHECK(mapping(shape(), std::array<int, 3>{{4, 1, 10}}) == gaps);
}

TEST_CASE("layout_stride - empty and unit extents, conversions and origin")
{
  using empty = pf::layout_stride::mapping<pf::extents<int, 2, 0, 4>>;
  STATIC_REQUIRE(empty::is_always_exhaustive() && empty().is_exhaustive());
  STATIC_REQUIRE(empty().stride(0) == 0 && empty().required_span_size() == 0);
  using shape = pf::extents<int, 3, 1>;
  constexpr pf::layout_stride::mapping<shape> unit(shape{}, pf::span<int const, 2>(singleton));
  STATIC_REQUIRE_FALSE(unit.is_exhaustive());
  STATIC_REQUIRE(pf::layout_stride::mapping<shape>().is_exhaustive());
  using point = pf::extents<int, 1, 1, 1>;
  CHECK_FALSE(pf::layout_stride::mapping<point>(point(), std::array<int, 3>{{2, 2, 2}}).is_exhaustive());
  using right = pf::layout_right::mapping<pf::extents<int, 2, 3>>;
  using mapping = pf::layout_stride::mapping<right::extents_type>;
  constexpr mapping m = right();
  STATIC_REQUIRE(m == right() && right() == m);
  STATIC_REQUIRE(m != shifted_mapping() && shifted_mapping() != m);
  STATIC_REQUIRE(std::is_constructible<mapping, shifted_mapping>::value);
  STATIC_REQUIRE_FALSE(std::is_convertible<shifted_mapping, mapping>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<mapping, nonunique_mapping>::value);
  STATIC_REQUIRE_FALSE(std::is_convertible<mapping, right>::value);
  STATIC_REQUIRE_FALSE(noexcept(right(m)));
  STATIC_REQUIRE(right(m) == right());
  STATIC_REQUIRE(std::is_convertible<pf::layout_stride::mapping<pf::extents<int>>, pf::layout_left::mapping<pf::extents<int>>>::value);
}

TEST_CASE("padded layouts - round the fastest dimension and exclude trailing padding")
{
  using shape = pf::extents<int, 3, 2, 5>;
  using left = pf::layout_left_padded<4>::mapping<shape>;
  using right = pf::layout_right_padded<4>::mapping<shape>;
  constexpr left l{};
  constexpr right r{};
  STATIC_REQUIRE(left::padding_value == 4 && right::padding_value == 4);
  STATIC_REQUIRE(std::is_empty<left>::value && std::is_empty<right>::value);
  STATIC_REQUIRE(l.stride(0) == 1 && l.stride(1) == 4 && l.stride(2) == 8);
  STATIC_REQUIRE(r.stride(0) == 16 && r.stride(1) == 8 && r.stride(2) == 1);
  STATIC_REQUIRE(l(1, 1, 2) == 21 && r(1, 1, 2) == 26);
  STATIC_REQUIRE(l.required_span_size() == 39 && r.required_span_size() == 45);
  STATIC_REQUIRE_FALSE(left::is_always_exhaustive() || r.is_exhaustive());
  STATIC_REQUIRE(pf::layout_left_padded<0>::mapping<shape>::is_always_exhaustive());
  STATIC_REQUIRE(pf::layout_right_padded<5>::mapping<shape>::is_always_exhaustive());
  STATIC_REQUIRE(pf::layout_right_padded<4>::mapping<pf::extents<int, 0, 5>>().required_span_size() == 0);
  STATIC_REQUIRE_FALSE(pf::layout_right_padded<4>::mapping<pf::extents<int, 0, 5>>().is_exhaustive());
  STATIC_REQUIRE_FALSE(std::is_constructible<left, right>::value);
  constexpr auto strides = r.strides();
  CHECK(strides[0] == 16);
  CHECK(strides[1] == 8);
  CHECK(strides[2] == 1);
}

TEST_CASE("padded layouts - runtime padding and stride-preserving conversions")
{
  using shape = pf::extents<int, 2, pf::dynamic_extent>;
  using dynamic = pf::layout_right_padded<>::mapping<shape>;
  using fixed = pf::layout_right_padded<4>::mapping<shape>;
  constexpr dynamic dense = shape(5);
  constexpr dynamic padded(shape(5), 4);
  STATIC_REQUIRE(dynamic::padding_value == pf::dynamic_extent);
  STATIC_REQUIRE(sizeof(dynamic) == 2 * sizeof(int));
  STATIC_REQUIRE(sizeof(pf::layout_left_padded<4>::mapping<shape>) == sizeof(int));
  STATIC_REQUIRE(dense.is_exhaustive() && !dynamic::is_always_exhaustive());
  STATIC_REQUIRE(dense != padded && padded.stride(0) == 8);
  STATIC_REQUIRE(dynamic(shape(5), rvalue_index{}).stride(0) == 7);
  STATIC_REQUIRE_FALSE(std::is_constructible<dynamic, shape, throwing_index>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<dynamic, shape, explicit_index>::value);
  STATIC_REQUIRE_FALSE(std::is_convertible<dynamic, fixed>::value);
  constexpr dynamic converted = fixed(padded);
  STATIC_REQUIRE(converted == padded);
  constexpr pf::layout_stride::mapping<shape> strided = padded;
  STATIC_REQUIRE(strided == padded && dynamic(strided) == padded);
  STATIC_REQUIRE_FALSE(std::is_convertible<decltype(strided), dynamic>::value);
  constexpr pf::layout_right::mapping<shape> right = dense;
  constexpr dynamic round_trip = right;
  STATIC_REQUIRE(round_trip == dense);
  using column_major = pf::layout_left_padded<>::mapping<shape>;
  constexpr column_major columns(shape(5), 3);
  constexpr pf::layout_stride::mapping<shape> spaced_columns = columns;
  STATIC_REQUIRE(column_major(spaced_columns).stride(1) == 3);
  STATIC_REQUIRE(columns(1, 4) == 13 && columns.required_span_size() == 14);
  using vector = pf::extents<int, 5>;
  constexpr pf::layout_left_padded<4>::mapping<vector> v = pf::layout_right_padded<8>::mapping<vector>();
  STATIC_REQUIRE(v(4) == 4 && v.is_always_exhaustive() && v.required_span_size() == 5);
}

namespace {

struct base_element {};
struct derived_element : base_element {};

alignas(64) constexpr int elements[] = {2, 3, 5, 7};

template<class Accessor>
void check_accessor()
{
  STATIC_REQUIRE(std::is_trivially_copyable<Accessor>::value);
  STATIC_REQUIRE(std::is_nothrow_default_constructible<Accessor>::value);
  STATIC_REQUIRE(std::is_same<typename Accessor::element_type, int const>::value);
  STATIC_REQUIRE(std::is_same<typename Accessor::reference, int const&>::value);
  STATIC_REQUIRE(std::is_same<typename Accessor::data_handle_type, int const*>::value);
  STATIC_REQUIRE(std::is_same<typename Accessor::offset_policy, pf::default_accessor<int const>>::value);

  constexpr Accessor a{};
  STATIC_REQUIRE(noexcept(a.access(elements, 2)));
  STATIC_REQUIRE(noexcept(a.offset(elements, 1)));
  STATIC_REQUIRE(&a.access(elements, 2) == elements + 2);
  STATIC_REQUIRE(a.offset(elements, 1) == elements + 1);
  constexpr typename Accessor::offset_policy shifted = a;
  STATIC_REQUIRE(shifted.access(a.offset(elements, 1), 2) == 7);
}

}  // namespace

TEST_CASE("default_accessor - element access and qualification conversions")
{
  using writable = pf::default_accessor<int>;
  using readable = pf::default_accessor<int const>;
  check_accessor<readable>();
  STATIC_REQUIRE(std::is_same<writable::offset_policy, writable>::value);
  STATIC_REQUIRE(std::is_convertible<writable, readable>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<readable, writable>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<writable, readable>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<pf::default_accessor<base_element>, pf::default_accessor<derived_element>>::value);
  constexpr readable a = writable{};
  STATIC_REQUIRE(a.access(elements, 1) == 3);
  STATIC_REQUIRE(a.offset(elements, 4) == elements + 4);

  int data[] = {1, 2};
  writable{}.access(data, 1) = 9;
  CHECK(data[1] == 9);
}

TEST_CASE("aligned_accessor - offsets use the default accessor")
{
  using aligned = pf::aligned_accessor<int, 64>;
  check_accessor<pf::aligned_accessor<int const, 64>>();
  STATIC_REQUIRE(aligned::byte_alignment == 64);
  STATIC_REQUIRE(std::is_same<aligned::offset_policy, pf::default_accessor<int>>::value);
  alignas(64) int data[] = {1, 2, 3};
  aligned a;
  a.access(data, 1) = 5;
  CHECK(data[1] == 5);
  aligned::offset_policy shifted = a;
  shifted.access(a.offset(data, 1), 1) = 7;
  CHECK(data[2] == 7);

  alignas(64) int volatile registers[] = {1, 2};
  pf::aligned_accessor<int volatile, 64> v;
  v.access(registers, 1) = 8;
  CHECK(*v.offset(registers, 1) == 8);
}

TEST_CASE("aligned_accessor - preserve element qualifications and only weaken implicit alignment")
{
  using strong = pf::aligned_accessor<int, 64>;
  using weak = pf::aligned_accessor<int const, 32>;
  using plain = pf::default_accessor<int>;
  using readable = pf::default_accessor<int const>;
  STATIC_REQUIRE(std::is_convertible<strong, weak>::value);
  STATIC_REQUIRE(std::is_nothrow_constructible<weak, strong>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<strong, pf::aligned_accessor<int, 32>>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<strong, pf::aligned_accessor<int const, 64>>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<pf::aligned_accessor<base_element, 32>, pf::aligned_accessor<derived_element, 64>>::value);

  STATIC_REQUIRE(std::is_nothrow_constructible<weak, plain>::value);
  STATIC_REQUIRE_FALSE(std::is_convertible<plain, weak>::value);
  STATIC_REQUIRE_FALSE(std::is_constructible<strong, readable>::value);
  STATIC_REQUIRE(std::is_convertible<strong, readable>::value);
  STATIC_REQUIRE(noexcept(static_cast<readable>(strong{})));
  STATIC_REQUIRE_FALSE(std::is_convertible<weak, plain>::value);
  constexpr strong a(plain{});
  constexpr weak b = a;
  constexpr readable c = a;
  STATIC_REQUIRE(b.access(elements, 0) == c.access(elements, 0));
}
