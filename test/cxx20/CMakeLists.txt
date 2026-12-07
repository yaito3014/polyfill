add_executable(yk_polyfill_cxx20_test)

target_sources(yk_polyfill_cxx20_test PRIVATE constant_wrapper.cpp function_ref.cpp unique_ptr.cpp optional.cpp toptional.cpp variant.cpp indirect.cpp polymorphic.cpp expected.cpp span.cpp)

set_target_properties(yk_polyfill_cxx20_test PROPERTIES CXX_EXTENSIONS OFF)

target_compile_definitions(
    yk_polyfill_cxx20_test
    PRIVATE YK_POLYFILL_CATCH2_MAJOR_VERSION=${YK_POLYFILL_CATCH2_MAJOR_VERSION}
)

target_compile_features(yk_polyfill_cxx20_test PRIVATE cxx_std_20)
target_link_libraries(
    yk_polyfill_cxx20_test
    PRIVATE yk::polyfill Catch2::Catch2WithMain
)

add_test(NAME yk_polyfill_cxx20_test COMMAND yk_polyfill_cxx20_test)

yk_polyfill_add_module_test_suite(
    20
    constant_wrapper.cpp
    expected.cpp
    function_ref.cpp
    indirect.cpp
    optional.cpp
    polymorphic.cpp
    span.cpp
    toptional.cpp
    unique_ptr.cpp
    variant.cpp
)
