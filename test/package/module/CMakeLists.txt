cmake_minimum_required(VERSION 3.28)

project(yk_polyfill_package_module_test LANGUAGES CXX)

find_package(yk_polyfill 0.0 REQUIRED)

include(${CMAKE_CURRENT_LIST_DIR}/../check_config.cmake)

add_executable(yk_polyfill_package_module_test main.cpp)
target_compile_features(yk_polyfill_package_module_test PRIVATE cxx_std_20)
target_link_libraries(yk_polyfill_package_module_test PRIVATE yk_polyfill::module)

enable_testing()
add_test(NAME yk_polyfill_package_module_test COMMAND yk_polyfill_package_module_test)
