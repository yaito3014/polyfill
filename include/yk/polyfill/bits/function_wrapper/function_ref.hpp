#ifndef YK_ZZ_POLYFILL_BITS_FUNCTION_WRAPPER_FUNCTION_REF_HPP
#define YK_ZZ_POLYFILL_BITS_FUNCTION_WRAPPER_FUNCTION_REF_HPP

#include "yk/polyfill/bits/function_wrapper/common.hpp"

#include <yk/polyfill/config.hpp>

#include <yk/polyfill/extension/invocable_traits.hpp>
#include <yk/polyfill/utility.hpp>  // constant_wrapper

namespace yk {

namespace polyfill {

template<class Signature>
class function_ref;

namespace detail {

template<class T>
struct is_specialization_of_constant_wrapper : false_type {};

#if YK_POLYFILL_CXX_VERSION >= 201703L
template<auto X, class C>
struct is_specialization_of_constant_wrapper<constant_wrapper<X, C>> : true_type {};

// [func.wrap.ref.ctor] mandate: if the constant callable is a (member) pointer it must
// not be null. The comparison is only formed in that case.
template<auto c, class F, bool = std::is_pointer<F>::value || std::is_member_pointer<F>::value>
struct cw_value_nonnull : true_type {};
template<auto c, class F>
struct cw_value_nonnull<c, F, true> : bool_constant<constant_wrapper<c, F>::value != nullptr> {};

// Whether T satisfies constant_wrapper's exposition-only constexpr-param concept, spelled out as xo::is_constexpr_param is.
template<class T, class = void>
struct cw_is_constexpr_param : false_type {};
template<class T>
struct cw_is_constexpr_param<T, void_t<constant_wrapper<T::value, typename std::decay<decltype(T::value)>::type>>> : true_type {};

// Second [func.wrap.ref.ctor] mandate of the no-object constructor: if every argument
// type is a constant (constexpr-param), the callable invoked with their constant values
// must not itself be constant-wrappable.
template<class Enable, auto Callable, class... ArgCw>
struct cw_invoke_result_wrappable : false_type {};
template<auto Callable, class... ArgCw>
struct cw_invoke_result_wrappable<void_t<constant_wrapper<polyfill::invoke(Callable, ArgCw::value...)>>, Callable, ArgCw...> : true_type {};

template<class... Args>
constexpr bool cw_all_args_constant() noexcept
{
  return sizeof...(Args) != 0 && (cw_is_constexpr_param<typename remove_cvref<Args>::type>::value && ...);
}

template<auto c, class F, bool Applies, class... Args>
struct cw_constant_call_mandate : true_type {};
template<auto c, class F, class... Args>
struct cw_constant_call_mandate<c, F, true, Args...>
    : bool_constant<!cw_invoke_result_wrappable<void, constant_wrapper<c, F>::value, typename remove_cvref<Args>::type...>::value> {};

template<class Sig>
struct drop_first_param;
template<class R, class First, class... Rest>
struct drop_first_param<R(First, Rest...)> {
  using type = R(Rest...);
};
template<class R, class First, class... Rest>
struct drop_first_param<R(First, Rest...) noexcept> {
  using type = R(Rest...) noexcept;
};

// The function_ref signature deduced by the two-argument constant_wrapper guide
// [func.wrap.ref.deduct].
template<class F, class T, class = void>
struct cw_deduced_signature {};

// invocable_traits exposes is_rvalue_reference only for member function pointers, so gate the
// access behind is_member_function_pointer rather than reading it in an unevaluated conjunction.
template<class F, bool = std::is_member_function_pointer<F>::value>
struct is_rvalue_ref_memfn : false_type {};
template<class F>
struct is_rvalue_ref_memfn<F, true> : bool_constant<extension::invocable_traits<F>::is_rvalue_reference> {};

// [func.wrap.ref.deduct] restricts this to R(G::*)(A...) cv opt& noexcept(E), so an
// rvalue-ref-qualified member function is not of the required form.
template<class F, class T>
struct cw_deduced_signature<F, T, typename std::enable_if<std::is_member_function_pointer<F>::value && !is_rvalue_ref_memfn<F>::value>::type> {
  using type = typename extension::invocable_traits<F>::function_type;
};

// A free function's leading parameter is the bound object, so drop it.
template<class F, class T>
struct cw_deduced_signature<F, T, typename std::enable_if<std::is_pointer<F>::value && std::is_function<typename std::remove_pointer<F>::type>::value>::type> {
  using type = typename drop_first_param<typename extension::invocable_traits<F>::function_type>::type;
};

template<class F, class T>
struct cw_deduced_signature<
    F, T, typename std::enable_if<std::is_member_object_pointer<F>::value, void_t<typename polyfill::invoke_result<F, T&>::type>>::type> {
  using result = typename polyfill::invoke_result<F, T&>::type;
  using type = result() noexcept;
};
#endif

template<bool Const>
struct cv_int_ref;

template<>
struct cv_int_ref</* Const = */ false> {
  using type = int&;
};

template<>
struct cv_int_ref</* Const = */ true> {
  using type = int const&;
};

template<bool Noexcept, class R, class... Args>
struct fn_ref {
  using type = R (&)(Args...);
};

#if __cpp_noexcept_function_type >= 201510L
template<class R, class... Args>
struct fn_ref</* Noexcept = */ true, R, Args...> {
  using type = R (&)(Args...) noexcept;
};
#endif

template<bool CurConst, bool CurNoexcept, bool Cv2Const, bool Noex2, class R, class... Args>
struct function_ref_spec_convertible : conjunction<
                                           std::is_convertible<typename fn_ref<Noex2, R, Args...>::type, typename fn_ref<CurNoexcept, R, Args...>::type>,
                                           std::is_convertible<typename cv_int_ref<CurConst>::type, typename cv_int_ref<Cv2Const>::type>> {};

template<class F, bool CurConst, bool CurNoexcept, class R, class... Args>
struct is_convertible_from_function_ref_specialization : false_type {};

template<bool CurConst, bool CurNoexcept, class R, class... Args>
struct is_convertible_from_function_ref_specialization<function_ref<R(Args...)>, CurConst, CurNoexcept, R, Args...>
    : function_ref_spec_convertible<CurConst, CurNoexcept, /* Cv2Const = */ false, /* Noex2 = */ false, R, Args...> {};

template<bool CurConst, bool CurNoexcept, class R, class... Args>
struct is_convertible_from_function_ref_specialization<function_ref<R(Args...) const>, CurConst, CurNoexcept, R, Args...>
    : function_ref_spec_convertible<CurConst, CurNoexcept, /* Cv2Const = */ true, /* Noex2 = */ false, R, Args...> {};

#if __cpp_noexcept_function_type >= 201510L

template<bool CurConst, bool CurNoexcept, class R, class... Args>
struct is_convertible_from_function_ref_specialization<function_ref<R(Args...) noexcept>, CurConst, CurNoexcept, R, Args...>
    : function_ref_spec_convertible<CurConst, CurNoexcept, /* Cv2Const = */ false, /* Noex2 = */ true, R, Args...> {};

template<bool CurConst, bool CurNoexcept, class R, class... Args>
struct is_convertible_from_function_ref_specialization<function_ref<R(Args...) const noexcept>, CurConst, CurNoexcept, R, Args...>
    : function_ref_spec_convertible<CurConst, CurNoexcept, /* Cv2Const = */ true, /* Noex2 = */ true, R, Args...> {};

#endif

}  // namespace detail

}  // namespace polyfill

}  // namespace yk

#define YK_POLYFILL_INCLUDE_FUNCTION_REF

// #define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
// #define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT
#include "yk/polyfill/bits/function_wrapper/function_ref.ipp"
#undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT

#define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
// #define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT
#include "yk/polyfill/bits/function_wrapper/function_ref.ipp"
#undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT

#if __cpp_noexcept_function_type >= 201510L

// #define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#  define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT
#  include "yk/polyfill/bits/function_wrapper/function_ref.ipp"
#  undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#  undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT

#  define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#  define YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT
#  include "yk/polyfill/bits/function_wrapper/function_ref.ipp"
#  undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_CONST
#  undef YK_POLYFILL_BITS_FUNCTION_WRAPPER_APPLY_NOEXCEPT

#endif

#undef YK_POLYFILL_INCLUDE_FUNCTION_REF

namespace yk {

namespace polyfill {

#if __cpp_deduction_guides >= 201703L

template<class F, typename std::enable_if<std::is_function<F>::value, std::nullptr_t>::type = nullptr>
function_ref(F*) -> function_ref<F>;

#  if YK_POLYFILL_CXX_VERSION >= 201703L
template<auto c, class F0, typename std::enable_if<std::is_function<typename std::remove_pointer<F0>::type>::value, std::nullptr_t>::type = nullptr>
function_ref(constant_wrapper<c, F0>) -> function_ref<typename std::remove_pointer<F0>::type>;

template<auto c, class F, class T, class Sig = typename detail::cw_deduced_signature<F, T>::type>
function_ref(constant_wrapper<c, F>, T&&) -> function_ref<Sig>;
#  endif

#endif

}  // namespace polyfill

}  // namespace yk

#endif  // YK_ZZ_POLYFILL_BITS_FUNCTION_WRAPPER_FUNCTION_REF_HPP
