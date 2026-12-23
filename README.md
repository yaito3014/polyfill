# yk_polyfill

A header-only C++ library that backports standard library features to older C++ standards.

All headers are included via `<yk/polyfill/...>`. Everything lives in the `yk::polyfill` namespace (extensions in `yk::polyfill::extension`).

## Features

### Standard Library Polyfills

| Header | Provides |
|--------|----------|
| `type_traits.hpp` | `void_t`, `bool_constant`, `conjunction`, `disjunction`, `negation`, `remove_cvref`, `type_identity`, `is_bounded_array`, `is_unbounded_array`, `is_null_pointer`, `is_swappable`, `is_nothrow_convertible`, `constant_wrapper` (requires C++20) |
| `concepts.hpp` | `ranges::swap` |
| `functional.hpp` | `invoke`, `invoke_r`, `is_invocable`, `is_nothrow_invocable`, `is_invocable_r`, `is_nothrow_invocable_r`, `invoke_result` |
| `utility.hpp` | `in_place_t`, `integer_sequence`, `make_index_sequence`, `exchange`, `as_const` |
| `memory.hpp` | `make_unique`, `unique_ptr`, `construct_at` |
| `new.hpp` | `launder` |
| `tuple.hpp` | `apply` |
| `optional.hpp` | `optional` with monadic operations and iterator support |
| `variant.hpp` | `variant`, `visit`, `monostate` |
| `bit.hpp` | `bit_cast` |
| `span.hpp` | `span`, `dynamic_extent`, `as_bytes`, `as_writable_bytes` (the latter two require C++17) |
| `indirect.hpp` | `indirect` |
| `polymorphic.hpp` | `polymorphic` |

### Extensions (`yk::polyfill::extension`)

| Header | Provides |
|--------|----------|
| `toptional.hpp` | `toptional<T, Traits>`, traits-customizable optional |
| `is_convertible_without_narrowing.hpp` | `is_convertible_without_narrowing<From, To>` |
| `specialization_of.hpp` | `is_specialization_of<T, Template>` |
| `pack_indexing.hpp` | `pack_indexing<I, Ts...>` |
| `always_false.hpp` | `always_false<Ts...>` |
| `ebo_storage.hpp` | `ebo_storage<T>` |

## Requirements

- CMake 3.23+
- C++11 or later

## Usage

### CMake

```cmake
find_package(yk_polyfill REQUIRED)
target_link_libraries(your_target PRIVATE yk_polyfill::yk_polyfill)
```

`FetchContent` and `add_subdirectory` define the same target:

```cmake
include(FetchContent)
FetchContent_Declare(yk_polyfill GIT_REPOSITORY https://github.com/yaito3014/polyfill.git GIT_TAG main)
FetchContent_MakeAvailable(yk_polyfill)
target_link_libraries(your_target PRIVATE yk_polyfill::yk_polyfill)
```

The one target serves every standard: the headers adapt to the standard `your_target` is compiled with.

### Code

```cpp
#include <yk/polyfill/optional.hpp>
#include <yk/polyfill/functional.hpp>

namespace pf = yk::polyfill;

pf::optional<int> opt = 42;
auto result = opt.and_then([](int x) -> pf::optional<int> { return x * 2; });
```

### Named module

With C++20, CMake 3.28 or later, and the Ninja or Visual Studio generator, configuring with `-DYK_POLYFILL_MODULE=ON` adds the `yk_polyfill::module` target, which provides the named module `yk.polyfill`:

```cmake
target_link_libraries(your_target PRIVATE yk_polyfill::module)
```

```cpp
import yk.polyfill;

namespace pf = yk::polyfill;
```

The module exports the same names as the headers, but no macros. It can be mixed with `#include <yk/polyfill/...>` in one program.
Import it after every `#include` in a source: GCC 16 and Clang with libc++ fail on standard headers included after importing a module that includes them.

Two compilers mishandle parts of the module that work through the headers:

- GCC 14 drops the deduction guides, so class template argument deduction of `span`, `unexpected`, and `function_ref` fails through `import`; including their headers before the import restores it. Odr-using `true_type::value` can also fail to link, and a source whose standard headers forward-declare `std::auto_ptr` without including `<memory>` gets a spurious `-Wattributes` warning, which including `<memory>` before the import avoids. GCC 15 handles all three.
- MSVC 19.44 (Visual Studio 2022) drops the specializations of standard templates for the library's types, such as `std::tuple_size` for `integer_sequence`, `std::hash` for `unique_ptr`, and `std::ranges::enable_view` for `span`. MSVC 19.5x handles them.

## Building and Testing

Tests are organized by the minimum C++ standard required to compile them (`test/cxx11/`, `test/cxx14/`, etc.). Which test suites are built is controlled by `CMAKE_CXX_STANDARD`:

```bash
# Build and run only cxx11 tests (default when CMAKE_CXX_STANDARD is not set)
cmake -B build-cxx11 -DCMAKE_CXX_STANDARD=11
cmake --build build-cxx11
ctest --test-dir build-cxx11

# Build and run all test suites (cxx11 through cxx26)
cmake -B build-cxx26 -DCMAKE_CXX_STANDARD=26
cmake --build build-cxx26
ctest --test-dir build-cxx26
```

A build with `-DCMAKE_CXX_STANDARD=N` includes only test suites whose required standard is `<= N`. All test builds use Catch2 v2.13.10.

## CI

Tested across:
- **Compilers**: GCC 14, Clang 21, MSVC 2022/2026
- **Standards**: C++11, 14, 17, 20, 23, 26
- **Platforms**: Ubuntu 24.04, Windows

## Contributing

- Every non-trivial change should include a test that would fail if the change were reverted.
- Place tests in the appropriate `test/cxxN/` directory based on the minimum C++ standard they require.
- For new `constexpr` guarantees, add or extend a `STATIC_REQUIRE` check in the relevant test suite.
- Build and test against all supported standards (C++11, 14, 17, 20, 23, 26) before submitting.
- AI-generated code is accepted, but the author is responsible for its quality and correctness. "The AI wrote it" is not an excuse for bugs or poor code. Neither humans nor AI are perfect. Mistakes happen, and that's fine. When issues are found, fix them constructively rather than blaming the tool or the person.

## AI Usage

Unfortunately for some people, this project is not AI-free. AI tools are used for writing code and tests. That said, the main author puts effort into reviewing all changes for correctness and ensuring they meet the project's standards.

## License

[MIT](LICENSE) — Copyright (c) 2026 Yaito Kakeyama
