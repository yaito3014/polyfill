cmake_minimum_required(VERSION 3.23)

project(yk_polyfill_package_header_test LANGUAGES CXX)

find_package(yk_polyfill 0.0 REQUIRED)

include(${CMAKE_CURRENT_LIST_DIR}/../check_config.cmake)

add_executable(yk_polyfill_package_header_test main.cpp)
target_link_libraries(yk_polyfill_package_header_test PRIVATE yk_polyfill::yk_polyfill)

enable_testing()
add_test(NAME yk_polyfill_package_header_test COMMAND yk_polyfill_package_header_test)
