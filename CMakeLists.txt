cmake_minimum_required(VERSION 3.23)

project(yk_polyfill VERSION 0.0.0 LANGUAGES CXX)

set(YK_POLYFILL_PREFIX ${CMAKE_CURRENT_SOURCE_DIR}/include/yk/polyfill)

include(GNUInstallDirs)

# library
add_library(yk_polyfill INTERFACE)
set_target_properties(yk_polyfill PROPERTIES EXPORT_NAME polyfill)
if(MSVC)
    target_compile_options(yk_polyfill INTERFACE /Zc:__cplusplus)
endif()
file(GLOB_RECURSE YK_POLYFILL_HEADERS ${YK_POLYFILL_PREFIX}/*.hpp ${YK_POLYFILL_PREFIX}/*.ipp)
target_sources(
    yk_polyfill
    INTERFACE
        FILE_SET yk_polyfill_headers_set
            TYPE HEADERS
            BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
            FILES ${YK_POLYFILL_HEADERS}
)

# alias
add_library(yk::polyfill ALIAS yk_polyfill)

# named module
option(
    YK_POLYFILL_MODULE
    "build the yk.polyfill named module (needs C++20, CMake 3.28, and the Ninja or Visual Studio generator)"
    OFF
)
if(YK_POLYFILL_MODULE)
    if(CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "YK_POLYFILL_MODULE needs CMake 3.28 or newer")
    endif()
    add_library(yk_polyfill_module STATIC)
    target_sources(
        yk_polyfill_module
        PUBLIC
            FILE_SET CXX_MODULES
                BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/modules
                FILES ${CMAKE_CURRENT_SOURCE_DIR}/modules/yk.polyfill.cppm
    )
    target_link_libraries(yk_polyfill_module PUBLIC yk_polyfill)
    # yk_polyfill supplies this path when building yk.polyfill here, but CMake 3.28 exports it to an installed module's
    # consumers only from the module target's own include directories.
    target_include_directories(
        yk_polyfill_module
        PRIVATE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_compile_features(yk_polyfill_module PUBLIC cxx_std_20)
    set_target_properties(yk_polyfill_module PROPERTIES EXPORT_NAME polyfill_module)
    add_library(yk::polyfill_module ALIAS yk_polyfill_module)
endif()

# test
option(YK_POLYFILL_BUILD_TESTING "build tests" ${PROJECT_IS_TOP_LEVEL})

if(YK_POLYFILL_BUILD_TESTING)
    include(CTest)
    add_subdirectory(test)
endif()

# install
install(
    TARGETS yk_polyfill
    EXPORT yk-polyfill-export
    FILE_SET yk_polyfill_headers_set
)

set(YK_POLYFILL_EXPORT_MODULE_ARGS)
if(TARGET yk_polyfill_module)
    # The interface unit is installed as source, since BMIs depend on the compiler and its flags.
    install(
        TARGETS yk_polyfill_module
        EXPORT yk-polyfill-export
        ARCHIVE
        FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yk/polyfill/modules
    )
    set(YK_POLYFILL_EXPORT_MODULE_ARGS CXX_MODULES_DIRECTORY cxx-modules)
endif()

install(
    EXPORT yk-polyfill-export
    FILE yk-polyfill-targets.cmake
    NAMESPACE yk::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yk/polyfill
    ${YK_POLYFILL_EXPORT_MODULE_ARGS}
)

include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/yk-polyfill-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/yk-polyfill-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yk/polyfill
    NO_SET_AND_CHECK_MACRO
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/yk-polyfill-config-version.cmake
    VERSION 0.0.0
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/yk-polyfill-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/yk-polyfill-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yk/polyfill
)

export(
    EXPORT yk-polyfill-export
    NAMESPACE yk::
    FILE ${CMAKE_CURRENT_BINARY_DIR}/yk-polyfill-targets.cmake
    ${YK_POLYFILL_EXPORT_MODULE_ARGS}
)

# CPS
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.3)
    install(
        PACKAGE_INFO yk-polyfill
        EXPORT yk-polyfill-export
        PROJECT yk_polyfill
    )
    export(
        PACKAGE_INFO yk-polyfill
        EXPORT yk-polyfill-export
        PROJECT yk_polyfill
    )
endif()
