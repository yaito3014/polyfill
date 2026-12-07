add_executable(yk_polyfill_cxx11_test)

target_sources(
    yk_polyfill_cxx11_test
    PRIVATE
        bit_cast.cpp
        integer_sequence.cpp
        integral_constant.cpp
        is_null_pointer.cpp
        is_bounded_array.cpp
        is_unbounded_array.cpp
        is_swappable_with.cpp
        is_swappable.cpp
        is_nothrow_convertible.cpp
        disjunction.cpp
        conjunction.cpp
        void_t.cpp
        remove_cvref.cpp
        make_unique.cpp
        unique_ptr.cpp
        negation.cpp
        invoke.cpp
        apply.cpp
        ranges_swap.cpp
        loose_swap.cpp
        exchange.cpp
        is_convertible_without_narrowing.cpp
        invocable_traits.cpp
        optional.cpp
        toptional.cpp
        variant.cpp
        indirect.cpp
        polymorphic.cpp
        function_ref.cpp
        launder.cpp
        move_only_function.cpp
        copyable_function.cpp
        expected.cpp
        span.cpp
)

set_target_properties(yk_polyfill_cxx11_test PROPERTIES CXX_EXTENSIONS OFF)

target_compile_definitions(
    yk_polyfill_cxx11_test
    PRIVATE YK_POLYFILL_CATCH2_MAJOR_VERSION=${YK_POLYFILL_CATCH2_MAJOR_VERSION}
)

target_compile_features(yk_polyfill_cxx11_test PRIVATE cxx_std_11)
target_link_libraries(
    yk_polyfill_cxx11_test
    PRIVATE yk::polyfill Catch2::Catch2WithMain
)

add_test(NAME yk_polyfill_cxx11_test COMMAND yk_polyfill_cxx11_test)

# Replaces the global operator new, so it is kept out of the shared test executable.
add_executable(yk_polyfill_cxx11_allocation_test)

target_sources(yk_polyfill_cxx11_allocation_test PRIVATE move_only_function_allocation.cpp)

set_target_properties(yk_polyfill_cxx11_allocation_test PROPERTIES CXX_EXTENSIONS OFF)

target_compile_definitions(
    yk_polyfill_cxx11_allocation_test
    PRIVATE YK_POLYFILL_CATCH2_MAJOR_VERSION=${YK_POLYFILL_CATCH2_MAJOR_VERSION}
)

target_compile_features(yk_polyfill_cxx11_allocation_test PRIVATE cxx_std_11)
target_link_libraries(
    yk_polyfill_cxx11_allocation_test
    PRIVATE yk::polyfill Catch2::Catch2WithMain
)

# The replaced allocation functions update global counters, which GCC by default assumes they do not.
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-fno-assume-sane-operators-new-delete YK_POLYFILL_HAVE_FNO_ASSUME_SANE_OPERATORS_NEW_DELETE)
if(YK_POLYFILL_HAVE_FNO_ASSUME_SANE_OPERATORS_NEW_DELETE)
    target_compile_options(yk_polyfill_cxx11_allocation_test PRIVATE -fno-assume-sane-operators-new-delete)
endif()

add_test(NAME yk_polyfill_cxx11_allocation_test COMMAND yk_polyfill_cxx11_allocation_test)

yk_polyfill_add_module_test_suite(
    11
    apply.cpp
    conjunction.cpp
    copyable_function.cpp
    disjunction.cpp
    exchange.cpp
    expected.cpp
    function_ref.cpp
    indirect.cpp
    integer_sequence.cpp
    integral_constant.cpp
    invocable_traits.cpp
    is_bounded_array.cpp
    is_convertible_without_narrowing.cpp
    is_nothrow_convertible.cpp
    is_null_pointer.cpp
    is_swappable.cpp
    is_swappable_with.cpp
    is_unbounded_array.cpp
    launder.cpp
    make_unique.cpp
    move_only_function.cpp
    negation.cpp
    optional.cpp
    polymorphic.cpp
    ranges_swap.cpp
    remove_cvref.cpp
    span.cpp
    toptional.cpp
    unique_ptr.cpp
    void_t.cpp
)
