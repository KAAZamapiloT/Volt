cmake_minimum_required(VERSION 3.20)

project(Volt
    VERSION 0.1.0
    LANGUAGES CXX
)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type (Debug, Release, RelWithDebInfo, MinSizeRel)" FORCE)
endif()

add_library(Volt INTERFACE)

target_compile_features(Volt
    INTERFACE
        cxx_std_23
)

target_include_directories(Volt
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Main executable
add_executable(volt
    main.cpp
)

target_link_libraries(volt
    PRIVATE Volt
)

# Tests
option(VOLT_BUILD_TESTS "Build Volt tests" ON)

if(VOLT_BUILD_TESTS)

    enable_testing()

    add_executable(volt_tests
        tests/basic.cpp
    )

    target_link_libraries(volt_tests
        PRIVATE Volt
    )

    target_include_directories(volt_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )

    add_test(
        NAME volt_tests
        COMMAND volt_tests
    )

    # ECS GoogleTest Target
    add_executable(volt_ecs_gtest
        tests/ecs_gtest.cpp
    )

    target_link_libraries(volt_ecs_gtest
        PRIVATE Volt
    )

    target_include_directories(volt_ecs_gtest
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )

    find_package(GTest QUIET)
    if(GTest_FOUND)
        target_link_libraries(volt_ecs_gtest PRIVATE GTest::gtest GTest::gtest_main)
    endif()

    add_test(
        NAME volt_ecs_gtest
        COMMAND volt_ecs_gtest
    )

endif()

# Benchmarks
option(VOLT_BUILD_BENCHMARKS "Build Volt benchmarks" ON)

if(VOLT_BUILD_BENCHMARKS)

    add_executable(volt_benchmarks
        benchmarks/main.cpp
    )

    target_link_libraries(volt_benchmarks
        PRIVATE Volt
    )

    target_include_directories(volt_benchmarks
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/benchmarks
    )

endif()
