cmake_minimum_required(VERSION 3.24)
project(PairsTrading LANGUAGES CXX)

# Toolchain and defaults
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sources
file(GLOB_RECURSE PROJ_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp)
file(GLOB_RECURSE PROJ_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

# Library
add_library(PairsTrading STATIC ${PROJ_SOURCES} ${PROJ_HEADERS})
target_include_directories(PairsTrading PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/external/fast_float/include
)
target_compile_definitions(PairsTrading PUBLIC OHLCV_HAVE_FAST_FLOAT=1)
target_compile_features(PairsTrading PUBLIC cxx_std_20)
set_target_properties(PairsTrading PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Clang friendly optimization flags without touching other compilers
target_compile_options(PairsTrading PRIVATE
        $<$<CXX_COMPILER_ID:AppleClang,Clang>:-O3>
        $<$<CXX_COMPILER_ID:AppleClang,Clang>:-mcpu=native>
        $<$<CXX_COMPILER_ID:AppleClang,Clang>:-ffp-contract=fast -fno-math-errno -fno-trapping-math>
        $<$<CXX_COMPILER_ID:AppleClang,Clang>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wdouble-promotion>
)
# Enable LTO in Release
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

# GoogleTest
include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Tests
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
if(TEST_SOURCES)
    add_executable(PairsTradingTests ${TEST_SOURCES})
    target_link_libraries(PairsTradingTests PRIVATE PairsTrading GTest::gtest GTest::gtest_main)
    target_compile_features(PairsTradingTests PUBLIC cxx_std_20)
    include(GoogleTest)
    gtest_discover_tests(PairsTradingTests)
endif()

# Optional main executable auto detected later without editing this file
set(_MAIN_CANDIDATES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/app/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/apps/main.cpp
)
foreach(_m IN LISTS _MAIN_CANDIDATES)
    if(EXISTS "${_m}")
        add_executable(PairsTradingMain "${_m}")
        target_link_libraries(PairsTradingMain PRIVATE PairsTrading)
        target_compile_features(PairsTradingMain PUBLIC cxx_std_20)
        break()
    endif()
endforeach()
