#ifndef YK_ZZ_POLYFILL_MDSPAN_HPP
#define YK_ZZ_POLYFILL_MDSPAN_HPP

#include <yk/polyfill/bits/core_traits.hpp>

#include <yk/polyfill/config.hpp>
#include <yk/polyfill/span.hpp>
#include <yk/polyfill/utility.hpp>

#include <array>
#include <limits>
#include <memory>
#include <type_traits>

#include <cstddef>
#include <cstdint>

namespace yk {

namespace polyfill {

namespace detail {

// Each prefix is shared by the next dimension, keeping the table construction linear.
template<class Metadata, std::size_t I>
struct dynamic_index : integral_constant<std::size_t, dynamic_index<Metadata, I - 1>::value + (Metadata::static_extents[I - 1] == dynamic_extent)> {};

template<class Metadata>
struct dynamic_index<Metadata, 0> : integral_constant<std::size_t, 0> {};

template<class Dimensions, std::size_t... Extents>
struct extents_metadata;

template<std::size_t... I, std::size_t... Extents>
struct extents_metadata<index_sequence<I...>, Extents...> {
  // The extra entry keeps both tables valid at rank zero and gives the total dynamic count.
  static constexpr std::size_t static_extents[sizeof...(Extents) + 1] = {Extents...};

  static constexpr std::size_t dynamic_indices[sizeof...(Extents) + 1] = {dynamic_index<extents_metadata, I>::value...};

  // Find the dimension where the prefix count first increases past the requested dynamic index.
  static constexpr std::size_t dynamic_index_inv(std::size_t compact_index, std::size_t first, std::size_t last) noexcept
  {
    return first == last                                             ? first
           : dynamic_indices[(first + last) / 2 + 1] > compact_index ? dynamic_index_inv(compact_index, first, (first + last) / 2)
                                                                     : dynamic_index_inv(compact_index, (first + last) / 2 + 1, last);
  }

  template<std::size_t... CompactIndices>
  static constexpr index_sequence<dynamic_index_inv(CompactIndices, 0, sizeof...(Extents))...> make_dynamic_dimensions(
      index_sequence<CompactIndices...>
  ) noexcept
  {
    return {};
  }
};

#if __cpp_inline_variables < 201606L
template<std::size_t... I, std::size_t... Extents>
constexpr std::size_t extents_metadata<index_sequence<I...>, Extents...>::static_extents[sizeof...(Extents) + 1];

template<std::size_t... I, std::size_t... Extents>
constexpr std::size_t extents_metadata<index_sequence<I...>, Extents...>::dynamic_indices[sizeof...(Extents) + 1];
#endif

template<std::size_t... Extents>
using extents_metadata_t = extents_metadata<make_index_sequence<sizeof...(Extents) + 1>, Extents...>;

template<class T, std::size_t N>
struct extents_storage {
  T values[N];

  constexpr T const& operator[](std::size_t i) const noexcept { return values[i]; }
  constexpr T get(std::size_t size, std::size_t compact_index) const noexcept { return size == dynamic_extent ? values[compact_index] : static_cast<T>(size); }
};

template<class T>
struct extents_storage<T, 0> {
  constexpr T get(std::size_t size, std::size_t) const noexcept { return static_cast<T>(size); }
};

template<class From, class To>
using is_extent_argument = conjunction<std::is_convertible<From, To>, std::is_nothrow_constructible<To, From>>;

}  // namespace detail

template<class IndexType, std::size_t... Extents>
class extents : private detail::extents_storage<IndexType, detail::extents_metadata_t<Extents...>::dynamic_indices[sizeof...(Extents)]> {
  using unqualified_index = typename std::remove_cv<IndexType>::type;
  static_assert(
      std::is_integral<IndexType>::value
          && (std::is_same<IndexType, typename std::make_signed<unqualified_index>::type>::value
              || std::is_same<IndexType, typename std::make_unsigned<unqualified_index>::type>::value),
      "IndexType must be a signed or unsigned integer type"
  );
  static_assert(
      conjunction<bool_constant<Extents == dynamic_extent || Extents <= static_cast<std::size_t>((std::numeric_limits<IndexType>::max)())>...>::value,
      "static extents must be representable in IndexType"
  );

  using metadata = detail::extents_metadata_t<Extents...>;

public:
  using index_type = IndexType;
  using size_type = typename std::make_unsigned<index_type>::type;
  using rank_type = std::size_t;

  static constexpr rank_type rank() noexcept { return sizeof...(Extents); }
  static constexpr rank_type rank_dynamic() noexcept { return metadata::dynamic_indices[rank()]; }
  static constexpr std::size_t static_extent(rank_type i) noexcept { return metadata::static_extents[i]; }
  constexpr index_type extent(rank_type i) const noexcept { return this->get(static_extent(i), metadata::dynamic_indices[i]); }

private:
  using storage = detail::extents_storage<index_type, rank_dynamic()>;
  using compact_indices = make_index_sequence<rank_dynamic()>;
  using dynamic_dimensions = decltype(metadata::make_dynamic_dimensions(compact_indices{}));

  template<bool Explicit, class OtherIndexType, std::size_t... OtherExtents>
  using enable_conversion = typename std::enable_if<
      sizeof...(OtherExtents) == rank()
          && conjunction<bool_constant<Extents == dynamic_extent || OtherExtents == dynamic_extent || Extents == OtherExtents>...>::value
          && Explicit
                 == (std::numeric_limits<index_type>::digits < std::numeric_limits<OtherIndexType>::digits
                     || disjunction<bool_constant<Extents != dynamic_extent && OtherExtents == dynamic_extent>...>::value),
      std::nullptr_t>::type;

  template<class Source, std::size_t... I>
  constexpr extents(Source const& source, index_sequence<I...>) noexcept : storage{static_cast<index_type>(polyfill::as_const(source[I]))...}
  {
  }

  template<class OtherIndexType, std::size_t... OtherExtents, std::size_t... I>
  constexpr extents(extents<OtherIndexType, OtherExtents...> const& other, index_sequence<I...>) noexcept : storage{static_cast<index_type>(other.extent(I))...}
  {
  }

public:
  constexpr extents() noexcept : storage{} {}

  template<class OtherIndexType, std::size_t... OtherExtents, enable_conversion<false, OtherIndexType, OtherExtents...> = nullptr>
  constexpr extents(extents<OtherIndexType, OtherExtents...> const& other) noexcept : extents(other, dynamic_dimensions{})
  {
  }

  template<class OtherIndexType, std::size_t... OtherExtents, enable_conversion<true, OtherIndexType, OtherExtents...> = nullptr>
  constexpr explicit extents(extents<OtherIndexType, OtherExtents...> const& other) noexcept : extents(other, dynamic_dimensions{})
  {
  }

  template<
      class... OtherIndexTypes, typename std::enable_if<
                                    (sizeof...(OtherIndexTypes) == rank_dynamic() || sizeof...(OtherIndexTypes) == rank())
                                        && conjunction<detail::is_extent_argument<OtherIndexTypes, index_type>...>::value,
                                    std::nullptr_t>::type = nullptr>
  constexpr explicit extents(OtherIndexTypes... exts) noexcept
      : extents(
            detail::extents_storage<index_type, sizeof...(exts)>{static_cast<index_type>(static_cast<OtherIndexTypes&&>(exts))...},
            typename std::conditional<sizeof...(exts) == rank_dynamic(), compact_indices, dynamic_dimensions>::type{}
        )
  {
  }

  template<
      class T, std::size_t N,
      typename std::enable_if<N == rank_dynamic() && detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  constexpr extents(span<T, N> exts) noexcept : extents(exts, compact_indices{})
  {
  }

  template<
      class T, std::size_t N,
      typename std::enable_if<N == rank() && N != rank_dynamic() && detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  constexpr explicit extents(span<T, N> exts) noexcept : extents(exts, dynamic_dimensions{})
  {
  }

  template<
      class T, std::size_t N,
      typename std::enable_if<N == rank_dynamic() && detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  YK_POLYFILL_CXX14_CONSTEXPR extents(std::array<T, N> const& exts) noexcept : extents(exts, compact_indices{})
  {
  }

  template<
      class T, std::size_t N,
      typename std::enable_if<N == rank() && N != rank_dynamic() && detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  YK_POLYFILL_CXX14_CONSTEXPR explicit extents(std::array<T, N> const& exts) noexcept : extents(exts, dynamic_dimensions{})
  {
  }

private:
  template<class Other>
  constexpr bool equal(Other const& other, rank_type first, rank_type last) const noexcept
  {
    return first == last
           || (last - first == 1 ? static_cast<size_type>(extent(first)) == static_cast<typename Other::size_type>(other.extent(first))
                                 : equal(other, first, (first + last) / 2) && equal(other, (first + last) / 2, last));
  }

public:
  template<class OtherIndexType, std::size_t... OtherExtents>
  friend constexpr bool operator==(extents const& lhs, extents<OtherIndexType, OtherExtents...> const& rhs) noexcept
  {
    return rank() == rhs.rank() && lhs.equal(rhs, 0, rank());
  }

#if __cpp_impl_three_way_comparison < 201907L
  template<class OtherIndexType, std::size_t... OtherExtents>
  friend constexpr bool operator!=(extents const& lhs, extents<OtherIndexType, OtherExtents...> const& rhs) noexcept
  {
    return !(lhs == rhs);
  }
#endif
};

#if __cpp_deduction_guides >= 201703L
template<class... Integrals, typename std::enable_if<conjunction<std::is_convertible<Integrals, std::size_t>...>::value, std::nullptr_t>::type = nullptr>
explicit extents(Integrals...) -> extents<std::size_t, detail::span_maybe_static_ext<Integrals>::value...>;
#endif

namespace detail {

template<class IndexType, class Dimensions>
struct make_dextents;

template<class IndexType, std::size_t... I>
struct make_dextents<IndexType, index_sequence<I...>> {
  using type = extents<IndexType, (static_cast<void>(I), dynamic_extent)...>;
};

}  // namespace detail

template<class IndexType, std::size_t Rank>
using dextents = typename detail::make_dextents<IndexType, make_index_sequence<Rank>>::type;

struct layout_left {
  template<class Extents>
  class mapping;
};

struct layout_right {
  template<class Extents>
  class mapping;
};

struct layout_stride {
  template<class Extents>
  class mapping;
};

template<std::size_t PaddingValue = dynamic_extent>
struct layout_left_padded {
  template<class Extents>
  class mapping;
};

template<std::size_t PaddingValue = dynamic_extent>
struct layout_right_padded {
  template<class Extents>
  class mapping;
};

namespace detail {

template<class T>
struct is_extents : false_type {};

template<class T, std::size_t... E>
struct is_extents<extents<T, E...>> : true_type {};

template<class E>
constexpr bool empty_space(E const& e, std::size_t first, std::size_t last) noexcept
{
  return first != last && (last - first == 1 ? e.extent(first) == 0 : empty_space(e, first, (first + last) / 2) || empty_space(e, (first + last) / 2, last));
}

// Divide the available range so the representability check itself cannot overflow.
template<class E>
constexpr std::uintmax_t remaining_capacity(std::uintmax_t limit, std::size_t first, std::size_t last) noexcept
{
  return first == last       ? limit
         : last - first == 1 ? limit / E::static_extent(first)
                             : remaining_capacity<E>(remaining_capacity<E>(limit, first, (first + last) / 2), (first + last) / 2, last);
}

template<class E, class... I>
using enable_indices =
    typename std::enable_if<sizeof...(I) == E::rank() && conjunction<is_extent_argument<I, typename E::index_type>...>::value, std::nullptr_t>::type;

template<class M, std::size_t... I>
constexpr std::array<typename M::index_type, sizeof...(I)> mapping_strides(M const& m, index_sequence<I...>) noexcept
{
  return {{m.stride(I)...}};
}

template<class Layout, class E>
class mapping_base : private E {
  static_assert(is_extents<E>::value, "Extents must be a specialization of extents");
  static_assert(
      E::rank_dynamic() != 0 || empty_space(E{}, 0, E::rank())
          || remaining_capacity<E>((std::numeric_limits<typename E::index_type>::max)(), 0, E::rank()) != 0,
      "the size of the index space must be representable in index_type"
  );

public:
  using layout_type = Layout;
  using extents_type = E;
  using index_type = typename E::index_type;
  using size_type = typename E::size_type;
  using rank_type = typename E::rank_type;

  constexpr E const& extents() const noexcept { return *this; }
  static constexpr bool is_always_unique() noexcept { return true; }
  static constexpr bool is_always_strided() noexcept { return true; }
  static constexpr bool is_unique() noexcept { return true; }
  static constexpr bool is_strided() noexcept { return true; }

protected:
  constexpr explicit mapping_base(E const& e) noexcept : E(e) {}
};

enum class layout_direction { left, right };

template<layout_direction Direction, std::size_t... Padding>
struct layout_order {
  static_assert(sizeof...(Padding) <= 1, "expected at most one padding value");

  static constexpr layout_direction direction = Direction;
  static constexpr bool padded = sizeof...(Padding) != 0;
  static constexpr std::size_t padding{Padding...};
};

template<class Layout>
struct layout_traits;

template<>
struct layout_traits<layout_left> : layout_order<layout_direction::left> {};

template<>
struct layout_traits<layout_right> : layout_order<layout_direction::right> {};

template<std::size_t P>
struct layout_traits<layout_left_padded<P>> : layout_order<layout_direction::left, P> {};

template<std::size_t P>
struct layout_traits<layout_right_padded<P>> : layout_order<layout_direction::right, P> {};

template<class M, class = void>
struct is_ordered_mapping : false_type {};

template<class M>
struct is_ordered_mapping<M, void_t<decltype(layout_traits<typename M::layout_type>::direction), typename M::extents_type>>
    : std::is_same<M, typename M::layout_type::template mapping<typename M::extents_type>> {};

template<class T>
constexpr T round_extent(T size, T padding) noexcept
{
  return padding == 0 || size % padding == 0 ? size : static_cast<T>(size - size % padding + padding);
}

template<class Layout, class E>
struct mapping_order : layout_traits<Layout> {
  using traits = layout_traits<Layout>;
  static constexpr std::size_t axis(std::size_t i) noexcept { return traits::direction == layout_direction::left ? i : E::rank() - 1 - i; }
  static constexpr std::size_t inner_extent = E::rank() < 2 ? 0 : E::static_extent(axis(0));
  static constexpr bool store_stride = traits::padded && E::rank() > 1 && (traits::padding == dynamic_extent || inner_extent == dynamic_extent);
  static constexpr std::size_t static_padding_stride = E::rank() < 2 ? 0 : store_stride ? dynamic_extent : round_extent(inner_extent, traits::padding);
  static constexpr std::uintmax_t max_index = (std::numeric_limits<typename E::index_type>::max)();
  static_assert(traits::padding == dynamic_extent || traits::padding <= max_index, "padding must be representable in index_type");
  static_assert(
      !traits::padded || store_stride || (static_padding_stride >= inner_extent && static_padding_stride <= max_index),
      "padding stride must fit in size_t and index_type"
  );
  static_assert(
      !traits::padded || E::rank() < 2 || store_stride || E::rank_dynamic() != 0 || empty_space(E{}, 0, E::rank())
          || remaining_capacity<E>(
                 max_index < dynamic_extent ? max_index : dynamic_extent, traits::direction == layout_direction::left ? 1 : 0,
                 traits::direction == layout_direction::right ? E::rank() - 1 : E::rank()
             ) >= static_padding_stride,
      "the padded size must fit in size_t and index_type"
  );
};

template<class T, class Order, bool Store = Order::store_stride>
struct padding_storage {
  constexpr explicit padding_storage(T) noexcept {}
  constexpr T padding_stride() const noexcept { return static_cast<T>(Order::static_padding_stride); }
};

template<class T, class Order>
struct padding_storage<T, Order, true> {
  T stride_;
  constexpr explicit padding_storage(T stride) noexcept : stride_(stride) {}
  constexpr T padding_stride() const noexcept { return stride_; }
};

template<class Layout, class E>
class ordered_mapping : public mapping_base<Layout, E>, private padding_storage<typename E::index_type, mapping_order<Layout, E>> {
public:
  using index_type = typename E::index_type;

private:
  using order = mapping_order<Layout, E>;
  using storage = padding_storage<index_type, order>;
  using base = mapping_base<Layout, E>;
  using mapping = typename Layout::template mapping<E>;

  constexpr index_type factor(std::size_t i) const noexcept
  {
    return order::padded && E::rank() > 1 && i == 0 ? this->padding_stride() : this->extents().extent(order::axis(i));
  }

  constexpr index_type product(std::size_t first, std::size_t last) const noexcept
  {
    return first == last       ? 1
           : last - first == 1 ? factor(first)
                               : static_cast<index_type>(static_cast<std::uintmax_t>(product(first, (first + last) / 2)) * product((first + last) / 2, last));
  }

  // Traverse from the fastest dimension so each stride factor is used only once.
  constexpr index_type offset(index_type const* indices, std::size_t i) const noexcept
  {
    return i == E::rank() ? 0 : static_cast<index_type>(indices[order::axis(i)] + factor(i) * offset(indices, i + 1));
  }

  template<class M>
  using source_order = mapping_order<typename M::layout_type, typename M::extents_type>;

  template<bool Explicit, class M, class Other = typename M::extents_type, class Source = layout_traits<typename M::layout_type>>
  using enable_conversion = typename std::enable_if<
      is_ordered_mapping<M>::value && std::is_constructible<E, Other>::value
          && (order::direction == Source::direction || (E::rank() <= 1 && (order::padded || !Source::padded)))
          && Explicit
                 == (!std::is_convertible<Other, E>::value
                     || (E::rank() > 1 && order::padded && Source::padded && (order::padding != dynamic_extent || Source::padding == dynamic_extent))),
      std::nullptr_t>::type;

  template<class M>
  static constexpr bool nothrow_conversion() noexcept
  {
    return !order::padded || order::direction != source_order<M>::direction;
  }

  template<class M>
  static constexpr typename M::index_type padding_stride_of(M const& other, true_type) noexcept
  {
    return other.stride(order::axis(1));
  }

  template<class M>
  static constexpr typename M::index_type padding_stride_of(M const&, false_type) noexcept
  {
    return 0;
  }

  template<class M>
  static constexpr index_type ordered_stride(M const& other) noexcept
  {
    using source = source_order<M>;
    static_assert(
        E::rank() <= 1
            || (order::padded && source::padded ? order::padding == dynamic_extent || source::padding == dynamic_extent || order::padding == source::padding
                                                : order::static_padding_stride == dynamic_extent || source::static_padding_stride == dynamic_extent
                                                      || order::static_padding_stride == source::static_padding_stride),
        "incompatible static padding"
    );
    return static_cast<index_type>(padding_stride_of(other, bool_constant<order::store_stride>{}));
  }

  template<class Other>
  using implicit_stride = bool_constant<E::rank() == 0 && std::is_convertible<Other, E>::value>;

  template<class M>
  using enable_comparison = typename std::enable_if<
      is_ordered_mapping<M>::value && M::extents_type::rank() == E::rank() && layout_traits<typename M::layout_type>::direction == order::direction
          && layout_traits<typename M::layout_type>::padded == order::padded,
      std::nullptr_t>::type;

protected:
  struct padding_tag {};
  constexpr ordered_mapping(E const& e, index_type padding, padding_tag) noexcept
      : base(e), storage(order::store_stride ? round_extent(e.extent(order::axis(0)), padding) : 0)
  {
  }

  constexpr bool exhaustive() const noexcept { return E::rank() < 2 || factor(0) == this->extents().extent(order::axis(0)); }

public:
  constexpr ordered_mapping() noexcept : ordered_mapping(E{}) {}

  constexpr ordered_mapping(E const& e) noexcept(!order::padded)
      : ordered_mapping(e, static_cast<index_type>(order::padding == dynamic_extent ? 0 : order::padding), padding_tag{})
  {
  }

  template<class M, enable_conversion<false, M> = nullptr>
  constexpr ordered_mapping(M const& other) noexcept(nothrow_conversion<M>()) : base(E(other.extents())), storage(ordered_stride(other))
  {
  }

  template<class M, enable_conversion<true, M> = nullptr>
  constexpr explicit ordered_mapping(M const& other) noexcept(nothrow_conversion<M>()) : base(E(other.extents())), storage(ordered_stride(other))
  {
  }

  template<class Other, typename std::enable_if<implicit_stride<Other>::value, std::nullptr_t>::type = nullptr>
  constexpr ordered_mapping(layout_stride::mapping<Other> const& other) : base(E(other.extents())), storage(0)
  {
  }

  template<class Other, typename std::enable_if<!implicit_stride<Other>::value && std::is_constructible<E, Other>::value, std::nullptr_t>::type = nullptr>
  constexpr explicit ordered_mapping(layout_stride::mapping<Other> const& other)
      : base(E(other.extents())), storage(static_cast<index_type>(padding_stride_of(other, bool_constant<order::store_stride>{})))
  {
  }

  template<std::size_t Rank = E::rank(), typename std::enable_if<(Rank > 0 || order::padded), std::nullptr_t>::type = nullptr>
  constexpr index_type stride(std::size_t i) const noexcept
  {
    return product(0, order::axis(i));
  }

  constexpr index_type required_span_size() const noexcept
  {
    return !order::padded || E::rank() < 2 ? product(0, E::rank())
           : empty_space(this->extents(), 0, E::rank())
               ? 0
               : static_cast<index_type>((product(1, E::rank()) - 1) * factor(0) + this->extents().extent(order::axis(0)));
  }

  template<class... I, enable_indices<E, I...> = nullptr>
  constexpr index_type operator()(I... i) const noexcept
  {
    return offset(extents_storage<index_type, E::rank() + 1>{static_cast<index_type>(static_cast<I&&>(i))...}.values, 0);
  }

  template<class M, enable_comparison<M> = nullptr>
  friend constexpr bool operator==(mapping const& a, M const& b) noexcept
  {
    using compare_padding = bool_constant<order::padded && (E::rank() > 1)>;
    return a.extents() == b.extents()
           && static_cast<std::uintmax_t>(padding_stride_of(a, compare_padding{})) == static_cast<std::uintmax_t>(padding_stride_of(b, compare_padding{}));
  }

#if __cpp_impl_three_way_comparison < 201907L
  template<class M, enable_comparison<M> = nullptr>
  friend constexpr bool operator!=(mapping const& a, M const& b) noexcept
  {
    return !(a == b);
  }
#endif
};

template<class Layout, class E>
class padded_mapping : public ordered_mapping<Layout, E> {
  using order = mapping_order<Layout, E>;
  using base = ordered_mapping<Layout, E>;

public:
  using base::base;
  static constexpr std::size_t padding_value = order::padding;

  static constexpr bool is_always_exhaustive() noexcept
  {
    return E::rank() < 2 || (!order::store_stride && order::static_padding_stride == order::inner_extent);
  }

  constexpr bool is_exhaustive() const noexcept { return this->exhaustive(); }

  constexpr std::array<typename E::index_type, E::rank()> strides() const noexcept { return mapping_strides(*this, make_index_sequence<E::rank()>{}); }
};

#if __cpp_inline_variables < 201606L
template<class Layout, class E>
constexpr std::size_t padded_mapping<Layout, E>::padding_value;
#endif

}  // namespace detail

template<class Extents>
class layout_left::mapping : public detail::ordered_mapping<layout_left, Extents> {
  using base = detail::ordered_mapping<layout_left, Extents>;

public:
  using base::base;
  constexpr mapping() noexcept = default;
  constexpr mapping(Extents const& e) noexcept : base(e) {}
  static constexpr bool is_always_exhaustive() noexcept { return true; }
  static constexpr bool is_exhaustive() noexcept { return true; }
};

template<class Extents>
class layout_right::mapping : public detail::ordered_mapping<layout_right, Extents> {
  using base = detail::ordered_mapping<layout_right, Extents>;

public:
  using base::base;
  constexpr mapping() noexcept = default;
  constexpr mapping(Extents const& e) noexcept : base(e) {}
  static constexpr bool is_always_exhaustive() noexcept { return true; }
  static constexpr bool is_exhaustive() noexcept { return true; }
};

template<std::size_t P>
template<class Extents>
class layout_left_padded<P>::mapping : public detail::padded_mapping<layout_left_padded<P>, Extents> {
  using base = detail::padded_mapping<layout_left_padded<P>, Extents>;

public:
  using base::base;
  constexpr mapping() noexcept = default;
  constexpr mapping(Extents const& e) : base(e) {}

  template<class T, typename std::enable_if<detail::is_extent_argument<T, typename Extents::index_type>::value, std::nullptr_t>::type = nullptr>
  constexpr mapping(Extents const& e, T padding) : base(e, static_cast<typename Extents::index_type>(static_cast<T&&>(padding)), typename base::padding_tag{})
  {
  }
};

template<std::size_t P>
template<class Extents>
class layout_right_padded<P>::mapping : public detail::padded_mapping<layout_right_padded<P>, Extents> {
  using base = detail::padded_mapping<layout_right_padded<P>, Extents>;

public:
  using base::base;
  constexpr mapping() noexcept = default;
  constexpr mapping(Extents const& e) : base(e) {}

  template<class T, typename std::enable_if<detail::is_extent_argument<T, typename Extents::index_type>::value, std::nullptr_t>::type = nullptr>
  constexpr mapping(Extents const& e, T padding) : base(e, static_cast<typename Extents::index_type>(static_cast<T&&>(padding)), typename base::padding_tag{})
  {
  }
};

namespace detail {

template<class M, class = void>
struct is_strided_mapping : false_type {};

template<class M>
struct is_strided_mapping<
    M, void_t<typename M::extents_type, bool_constant<M::is_always_strided()>, bool_constant<M::is_always_unique()>, bool_constant<M::is_always_exhaustive()>>>
    : conjunction<
          is_extents<typename M::extents_type>, std::is_same<decltype(M::is_always_strided()), bool>, std::is_same<decltype(M::is_always_unique()), bool>,
          std::is_same<decltype(M::is_always_exhaustive()), bool>, bool_constant<M::is_always_strided()>> {};

template<class M>
using is_layout_stride_mapping = std::is_same<M, layout_stride::mapping<typename M::extents_type>>;

template<class E, std::size_t... I>
constexpr bool has_static_zero(index_sequence<I...>) noexcept
{
  return disjunction<bool_constant<E::static_extent(I) == 0>...>::value;
}

}  // namespace detail

template<class Extents>
class layout_stride::mapping : public detail::mapping_base<layout_stride, Extents> {
  using base = detail::mapping_base<layout_stride, Extents>;
  using dimensions = make_index_sequence<Extents::rank()>;

public:
  using index_type = typename Extents::index_type;
  using rank_type = typename Extents::rank_type;

private:
  detail::extents_storage<index_type, Extents::rank()> strides_;

  template<class Source, std::size_t... I>
  constexpr mapping(Extents const& e, Source const& strides, index_sequence<I...>) noexcept
      : base(e), strides_{static_cast<index_type>(polyfill::as_const(strides[I]))...}
  {
  }

  template<class M, std::size_t... I>
  constexpr mapping(M const& other, index_sequence<I...>) noexcept : base(Extents(other.extents())), strides_{static_cast<index_type>(other.stride(I))...}
  {
  }

  template<bool Explicit, class M>
  using enable_conversion = typename std::enable_if<
      detail::is_strided_mapping<M>::value && M::is_always_unique() && std::is_constructible<Extents, typename M::extents_type>::value
          && Explicit
                 == (!std::is_convertible<typename M::extents_type, Extents>::value
                     || (!detail::is_ordered_mapping<M>::value && !detail::is_layout_stride_mapping<M>::value)),
      std::nullptr_t>::type;

  constexpr bool empty() const noexcept { return detail::empty_space(this->extents(), 0, Extents::rank()); }

  constexpr index_type offset(index_type const* indices, rank_type first, rank_type last) const noexcept
  {
    return first == last       ? 0
           : last - first == 1 ? static_cast<index_type>((indices ? indices[first] : this->extents().extent(first) - 1) * stride(first))
                               : static_cast<index_type>(offset(indices, first, (first + last) / 2) + offset(indices, (first + last) / 2, last));
  }

  // In a packed permutation the smaller strides account for every preceding
  // factor. Ties add only unit extents, so no sorting or scratch array is needed.
  constexpr index_type packed_stride(index_type s, rank_type i) const noexcept
  {
    return i == Extents::rank() ? 1 : static_cast<index_type>((stride(i) < s ? this->extents().extent(i) : 1) * packed_stride(s, i + 1));
  }

  static constexpr bool all_equal(bool const (&matches)[Extents::rank() + 1], rank_type i) noexcept
  {
    return i == Extents::rank() || (matches[i] && all_equal(matches, i + 1));
  }

  constexpr bool packed(rank_type i) const noexcept { return i == Extents::rank() || (stride(i) == packed_stride(stride(i), 0) && packed(i + 1)); }

  template<class M, std::size_t... I>
  constexpr bool equal(M const& other, index_sequence<I...>) const noexcept
  {
    return this->extents() == other.extents() && (empty() || other((static_cast<void>(I), 0)...) == 0)
           && all_equal({(stride(I) == other.stride(I))..., true}, 0);
  }

  template<class M>
  using enable_comparison = typename std::enable_if<detail::is_strided_mapping<M>::value && M::extents_type::rank() == Extents::rank(), std::nullptr_t>::type;

public:
  constexpr mapping() noexcept : mapping(layout_right::mapping<Extents>{}, dimensions{}) {}

  template<class T, typename std::enable_if<detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  constexpr mapping(Extents const& e, span<T, Extents::rank()> strides) noexcept : mapping(e, strides, dimensions{})
  {
  }

  template<class T, typename std::enable_if<detail::is_extent_argument<T const&, index_type>::value, std::nullptr_t>::type = nullptr>
  YK_POLYFILL_CXX14_CONSTEXPR mapping(Extents const& e, std::array<T, Extents::rank()> const& strides) noexcept : mapping(e, strides, dimensions{})
  {
  }

  template<class M, enable_conversion<false, M> = nullptr>
  constexpr mapping(M const& other) noexcept : mapping(other, dimensions{})
  {
  }

  template<class M, enable_conversion<true, M> = nullptr>
  constexpr explicit mapping(M const& other) noexcept : mapping(other, dimensions{})
  {
  }

  constexpr index_type stride(rank_type i) const noexcept { return strides_.get(dynamic_extent, i); }
  constexpr std::array<index_type, Extents::rank()> strides() const noexcept { return detail::mapping_strides(*this, dimensions{}); }

  constexpr index_type required_span_size() const noexcept { return empty() ? 0 : static_cast<index_type>(1 + offset(nullptr, 0, Extents::rank())); }

  template<class... I, detail::enable_indices<Extents, I...> = nullptr>
  constexpr index_type operator()(I... i) const noexcept
  {
    return offset(detail::extents_storage<index_type, Extents::rank() + 1>{static_cast<index_type>(static_cast<I&&>(i))...}.values, 0, Extents::rank());
  }

  static constexpr bool is_always_exhaustive() noexcept { return Extents::rank() == 0 || detail::has_static_zero<Extents>(dimensions{}); }
  constexpr bool is_exhaustive() const noexcept { return empty() || packed(0); }

  template<class M, enable_comparison<M> = nullptr>
  friend constexpr bool operator==(mapping const& a, M const& b) noexcept
  {
    return a.equal(b, dimensions{});
  }

#if __cpp_impl_three_way_comparison < 201907L
  template<class M, enable_comparison<M> = nullptr>
  friend constexpr bool operator!=(mapping const& a, M const& b) noexcept
  {
    return !(a == b);
  }

  template<class M, enable_comparison<M> = nullptr, typename std::enable_if<!detail::is_layout_stride_mapping<M>::value, std::nullptr_t>::type = nullptr>
  friend constexpr bool operator==(M const& a, mapping const& b) noexcept
  {
    return b == a;
  }

  template<class M, enable_comparison<M> = nullptr, typename std::enable_if<!detail::is_layout_stride_mapping<M>::value, std::nullptr_t>::type = nullptr>
  friend constexpr bool operator!=(M const& a, mapping const& b) noexcept
  {
    return !(b == a);
  }
#endif
};

namespace detail {

template<class T, class = void>
struct is_accessor_element : false_type {};

template<class T>
struct is_accessor_element<T, void_t<decltype(sizeof(T))>>
    : bool_constant<std::is_object<T>::value && !std::is_array<T>::value && !std::is_abstract<T>::value> {};

template<class From, class To>
using enable_accessor_conversion = typename std::enable_if<std::is_convertible<From (*)[], To (*)[]>::value, std::nullptr_t>::type;

}  // namespace detail

template<class ElementType>
struct default_accessor {
  static_assert(detail::is_accessor_element<ElementType>::value, "ElementType must be a complete, non-abstract, non-array object type");

  using offset_policy = default_accessor;
  using element_type = ElementType;
  using reference = element_type&;
  using data_handle_type = element_type*;

  constexpr default_accessor() noexcept = default;

  template<class OtherElementType, detail::enable_accessor_conversion<OtherElementType, element_type> = nullptr>
  constexpr default_accessor(default_accessor<OtherElementType>) noexcept
  {
  }

  constexpr reference access(data_handle_type p, std::size_t i) const noexcept { return p[i]; }
  constexpr data_handle_type offset(data_handle_type p, std::size_t i) const noexcept { return p + i; }
};

template<class ElementType, std::size_t ByteAlignment>
struct aligned_accessor {
  static_assert(detail::is_accessor_element<ElementType>::value, "ElementType must be a complete, non-abstract, non-array object type");
  static_assert(ByteAlignment != 0 && (ByteAlignment & (ByteAlignment - 1)) == 0, "ByteAlignment must be a power of two");
  static_assert(ByteAlignment >= alignof(ElementType), "ByteAlignment must be at least alignof(ElementType)");

  using offset_policy = default_accessor<ElementType>;
  using element_type = ElementType;
  using reference = element_type&;
  using data_handle_type = element_type*;

  static constexpr std::size_t byte_alignment = ByteAlignment;

private:
  // GCC's alignment builtin takes const void*. Restore volatile before dereferencing.
  using hint_pointer = typename std::remove_volatile<element_type>::type*;

  static constexpr data_handle_type aligned(data_handle_type p) noexcept
  {
#if __cpp_lib_assume_aligned >= 201811L
    return std::assume_aligned<byte_alignment>(const_cast<hint_pointer>(p));
#elif defined(__has_builtin)
#  if __has_builtin(__builtin_assume_aligned) && __has_builtin(__builtin_is_constant_evaluated)
    return __builtin_is_constant_evaluated() ? p : static_cast<data_handle_type>(__builtin_assume_aligned(const_cast<hint_pointer>(p), byte_alignment));
#  else
    return p;
#  endif
#else
    return p;
#endif
  }

public:
  constexpr aligned_accessor() noexcept = default;

  template<
      class OtherElementType, std::size_t OtherByteAlignment, detail::enable_accessor_conversion<OtherElementType, element_type> = nullptr,
      typename std::enable_if<(OtherByteAlignment >= byte_alignment), std::nullptr_t>::type = nullptr>
  constexpr aligned_accessor(aligned_accessor<OtherElementType, OtherByteAlignment>) noexcept
  {
  }

  template<class OtherElementType, detail::enable_accessor_conversion<OtherElementType, element_type> = nullptr>
  constexpr explicit aligned_accessor(default_accessor<OtherElementType>) noexcept
  {
  }

  template<class OtherElementType, detail::enable_accessor_conversion<element_type, OtherElementType> = nullptr>
  constexpr operator default_accessor<OtherElementType>() const noexcept
  {
    return {};
  }

  constexpr reference access(data_handle_type p, std::size_t i) const noexcept { return aligned(p)[i]; }
  constexpr data_handle_type offset(data_handle_type p, std::size_t i) const noexcept { return aligned(p) + i; }
};

#if __cpp_inline_variables < 201606L
template<class ElementType, std::size_t ByteAlignment>
constexpr std::size_t aligned_accessor<ElementType, ByteAlignment>::byte_alignment;
#endif

}  // namespace polyfill

}  // namespace yk

#endif  // YK_ZZ_POLYFILL_MDSPAN_HPP
