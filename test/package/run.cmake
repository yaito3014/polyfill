# Installs yk_polyfill to a temporary prefix, then builds and runs the consumer
# projects next to this script against it with the CMake running the script:
#
#   cmake -D YK_POLYFILL_PACKAGE_TEST_DIR=<dir> [-D YK_POLYFILL_MODULE=ON]
#         [-D "YK_POLYFILL_PACKAGE_TEST_CMAKE_ARGS=-G;Ninja;-DCMAKE_CXX_COMPILER=clang++"]
#         -P test/package/run.cmake
#
# YK_POLYFILL_PACKAGE_TEST_CMAKE_ARGS is passed to every configure step.

cmake_minimum_required(VERSION 3.23)

if(NOT YK_POLYFILL_PACKAGE_TEST_DIR)
    message(FATAL_ERROR "set YK_POLYFILL_PACKAGE_TEST_DIR to a scratch directory")
endif()
if(NOT DEFINED YK_POLYFILL_MODULE)
    set(YK_POLYFILL_MODULE OFF)
endif()

get_filename_component(yk_polyfill_source_dir "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
get_filename_component(yk_polyfill_test_dir "${YK_POLYFILL_PACKAGE_TEST_DIR}" ABSOLUTE)
set(yk_polyfill_prefix "${yk_polyfill_test_dir}/prefix")

# The directory is emptied first, so it must be empty or left by an earlier run.
set(yk_polyfill_test_dir_marker "${yk_polyfill_test_dir}/.yk_polyfill_package_test")
file(GLOB yk_polyfill_test_dir_entries LIST_DIRECTORIES true "${yk_polyfill_test_dir}/*" "${yk_polyfill_test_dir}/.*")
if(yk_polyfill_test_dir_entries AND NOT EXISTS "${yk_polyfill_test_dir_marker}")
    message(
        FATAL_ERROR
        "YK_POLYFILL_PACKAGE_TEST_DIR is not empty and was not made by this script: ${yk_polyfill_test_dir}"
    )
endif()
file(REMOVE_RECURSE "${yk_polyfill_test_dir}")
file(WRITE "${yk_polyfill_test_dir_marker}" "")

function(yk_polyfill_package_test_run)
    execute_process(COMMAND ${ARGN} COMMAND_ERROR_IS_FATAL ANY)
endfunction()

yk_polyfill_package_test_run(
    "${CMAKE_COMMAND}" -S "${yk_polyfill_source_dir}" -B "${yk_polyfill_test_dir}/yk_polyfill"
    ${YK_POLYFILL_PACKAGE_TEST_CMAKE_ARGS}
    -DCMAKE_BUILD_TYPE=Release
    "-DCMAKE_INSTALL_PREFIX=${yk_polyfill_prefix}"
    -DYK_POLYFILL_BUILD_TESTING=OFF
    -DYK_POLYFILL_INSTALL=ON
    "-DYK_POLYFILL_MODULE=${YK_POLYFILL_MODULE}"
)
yk_polyfill_package_test_run("${CMAKE_COMMAND}" --build "${yk_polyfill_test_dir}/yk_polyfill" --config Release)
yk_polyfill_package_test_run("${CMAKE_COMMAND}" --install "${yk_polyfill_test_dir}/yk_polyfill" --config Release)

set(yk_polyfill_consumers header)
if(YK_POLYFILL_MODULE)
    list(APPEND yk_polyfill_consumers module)
endif()

foreach(consumer IN LISTS yk_polyfill_consumers)
    set(consumer_binary_dir "${yk_polyfill_test_dir}/${consumer}")
    yk_polyfill_package_test_run(
        "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/${consumer}" -B "${consumer_binary_dir}"
        ${YK_POLYFILL_PACKAGE_TEST_CMAKE_ARGS}
        -DCMAKE_BUILD_TYPE=Release
        "-DCMAKE_PREFIX_PATH=${yk_polyfill_prefix}"
    )
    yk_polyfill_package_test_run("${CMAKE_COMMAND}" --build "${consumer_binary_dir}" --config Release)
    get_filename_component(cmake_bin_dir "${CMAKE_COMMAND}" DIRECTORY)
    yk_polyfill_package_test_run(
        "${cmake_bin_dir}/ctest" --test-dir "${consumer_binary_dir}" -C Release --output-on-failure --no-tests=error
    )
endforeach()

message(STATUS "yk_polyfill package test passed: ${yk_polyfill_consumers}")
