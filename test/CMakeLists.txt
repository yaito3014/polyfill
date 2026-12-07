option(YK_POLYFILL_CI "for CI" OFF)

set(CMAKE_COLOR_DIAGNOSTICS ${YK_POLYFILL_CI})

if(DEFINED CMAKE_CXX_STANDARD)
    set(YK_POLYFILL_CXX_STANDARD ${CMAKE_CXX_STANDARD})
else()
    set(YK_POLYFILL_CXX_STANDARD 11)
endif()

# Fetches Catch2 in a function scope so that the variables set to configure it do not leak into the test suites.
function(yk_polyfill_fetch_catch2 cxx_standard out_major_version)
    include(FetchContent)
    if(${cxx_standard} LESS 14)
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v2.13.10
            GIT_SHALLOW ON
        )

        set(CMAKE_POSITION_INDEPENDENT_CODE ON)
        set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
        set(CATCH_BUILD_STATIC_LIBRARY ON)
        FetchContent_MakeAvailable(Catch2)

        # Catch2 v2 uses std::nothrow without including <new>, which libc++ does not provide transitively.
        include(CheckCXXSourceCompiles)
        check_cxx_source_compiles(
            "#include <cstddef>\n#ifndef _LIBCPP_VERSION\n#error not libc++\n#endif\nint main() {}"
            YK_POLYFILL_STDLIB_IS_LIBCXX
        )
        if(YK_POLYFILL_STDLIB_IS_LIBCXX)
            target_compile_options(Catch2 INTERFACE "SHELL:-include new")
        endif()

        set(${out_major_version} 2 PARENT_SCOPE)
    else()
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.11.0
            GIT_SHALLOW ON
        )
        FetchContent_MakeAvailable(Catch2)

        set(${out_major_version} 3 PARENT_SCOPE)
    endif()
endfunction()

# Builds the given sources of a suite again, through `import yk.polyfill;` instead of the headers.
# Sources that use detail:: or YK_POLYFILL_* macros are left out, since import provides neither.
# The sources import yk.polyfill after every #include: GCC 16 and Clang with libc++ fail on std headers included after
# importing a module that includes them.
function(yk_polyfill_add_module_test_suite cxx_version)
    if(NOT TARGET yk_polyfill_module OR YK_POLYFILL_CXX_STANDARD LESS 20)
        return()
    endif()
    set(sources ${ARGN})
    foreach(excluded ${YK_POLYFILL_MODULE_TEST_EXCLUDED})
        if(excluded MATCHES "^cxx${cxx_version}/(.*)$")
            list(REMOVE_ITEM sources ${CMAKE_MATCH_1})
        endif()
    endforeach()
    set(target_name yk_polyfill_cxx${cxx_version}_module_test)
    add_executable(${target_name} ${sources})
    set_target_properties(
        ${target_name}
        PROPERTIES
            CXX_EXTENSIONS OFF
            # CMP0155 is OLD under the minimum version 3.23, so sources are not scanned for imports by default.
            CXX_SCAN_FOR_MODULES ON
    )
    target_compile_definitions(
        ${target_name}
        PRIVATE YK_POLYFILL_TEST_MODULE YK_POLYFILL_CATCH2_MAJOR_VERSION=${YK_POLYFILL_CATCH2_MAJOR_VERSION}
    )
    # GCC 14 warns that std::auto_ptr's deprecation comes after its definition when it merges the forward declaration that
    # Catch2's libstdc++ headers give the importer with the definition from <memory> in the module.
    target_compile_options(
        ${target_name}
        PRIVATE $<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,15>>:-Wno-attributes>
    )
    target_link_libraries(${target_name} PRIVATE yk::polyfill_module Catch2::Catch2WithMain)
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

# Clang 21 and GCC 14 reject importing a module built with GNU extensions into a translation unit built without them.
if(TARGET yk_polyfill_module)
    set_target_properties(yk_polyfill_module PROPERTIES CXX_EXTENSIONS OFF)
endif()

# Module test sources, as cxxNN/<source>, that the compiler fails on through import although the module is well-formed.
set(YK_POLYFILL_MODULE_TEST_EXCLUDED)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 15)
    # GCC 14 drops the deduction guides in the global module fragment, which [module.global.frag]/3 keeps along with their
    # class template, and leaves true_type::value undefined in the importer.
    list(
        APPEND YK_POLYFILL_MODULE_TEST_EXCLUDED
        cxx11/integral_constant.cpp
        cxx17/expected.cpp
        cxx17/span.cpp
        cxx20/function_ref.cpp
        cxx20/span.cpp
    )
endif()
if(MSVC AND MSVC_VERSION LESS 1950)
    # MSVC 19.44 loses the specializations of std templates in the global module fragment, which [module.global.frag]/3
    # keeps along with the primary template the module names.
    list(APPEND YK_POLYFILL_MODULE_TEST_EXCLUDED cxx11/integer_sequence.cpp cxx20/span.cpp)
endif()

set(YK_POLYFILL_CXX_VERSIONS 11 14 17 20 23 26)

foreach(required_cxx_version ${YK_POLYFILL_CXX_VERSIONS})
    if(${required_cxx_version} GREATER ${YK_POLYFILL_CXX_STANDARD})
        continue()
    endif()

    yk_polyfill_fetch_catch2(${YK_POLYFILL_CXX_STANDARD} YK_POLYFILL_CATCH2_MAJOR_VERSION)

    set_target_properties(Catch2WithMain PROPERTIES CXX_EXTENSIONS OFF)

    if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/cxx${required_cxx_version})
        add_subdirectory(cxx${required_cxx_version})
    endif()
endforeach()
