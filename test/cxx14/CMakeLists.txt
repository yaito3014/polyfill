add_executable(yk_polyfill_cxx14_test)

target_sources(
    yk_polyfill_cxx14_test
    PRIVATE
        ranges_swap.cpp
        loose_swap.cpp
        optional.cpp
        toptional.cpp
        variant.cpp
        expected.cpp
        integer_sequence.cpp
        span.cpp
)

set_target_properties(yk_polyfill_cxx14_test PROPERTIES CXX_EXTENSIONS OFF)

target_compile_definitions(
    yk_polyfill_cxx14_test
    PRIVATE YK_POLYFILL_CATCH2_MAJOR_VERSION=${YK_POLYFILL_CATCH2_MAJOR_VERSION}
)

target_compile_features(yk_polyfill_cxx14_test PRIVATE cxx_std_14)
target_link_libraries(
    yk_polyfill_cxx14_test
    PRIVATE yk::polyfill Catch2::Catch2WithMain
)

add_test(NAME yk_polyfill_cxx14_test COMMAND yk_polyfill_cxx14_test)

yk_polyfill_add_module_test_suite(
    14
    expected.cpp
    integer_sequence.cpp
    optional.cpp
    ranges_swap.cpp
    span.cpp
    variant.cpp
)
