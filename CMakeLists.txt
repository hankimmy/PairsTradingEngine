cmake_minimum_required(VERSION 3.16)
project(PairsTrading LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # CLion indexing

file(GLOB_RECURSE OHLCV_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp)
file(GLOB_RECURSE OHLCV_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_library(ohlcv STATIC
        ${OHLCV_SOURCES}
        ${OHLCV_HEADERS}
        include/pairs/model.hpp
)

target_include_directories(ohlcv PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/external/fast_float/include
)

target_compile_definitions(ohlcv PUBLIC OHLCV_HAVE_FAST_FLOAT=1)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU|AppleClang")
    target_compile_options(ohlcv PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(ohlcv PRIVATE /W4)
endif()

add_executable(PairsTrading ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
target_link_libraries(PairsTrading PRIVATE ohlcv)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/include PREFIX "Header Files" FILES ${OHLCV_HEADERS})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src     PREFIX "Source Files" FILES ${OHLCV_SOURCES})

file(GLOB DATA_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/*)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/data PREFIX "Data" FILES ${DATA_FILES})

add_custom_target(copy_data ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        ${CMAKE_CURRENT_BINARY_DIR}/data
        COMMENT "Copying data directory"
)
add_dependencies(PairsTrading copy_data)

# -------------------------------
# Unit tests with GoogleTest
# -------------------------------
include(FetchContent)
FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
)
# For CLion/MSVC: avoid overriding parent compiler/linker flags
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Auto-discover test sources (you can add more later)
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)

add_executable(pairs_tests ${TEST_SOURCES})
target_link_libraries(pairs_tests PRIVATE
        ohlcv
        GTest::gtest_main
)

# Make data available next to the test binary
add_custom_target(copy_test_data ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        ${CMAKE_CURRENT_BINARY_DIR}/data
        COMMENT "Copying test data directory for tests"
)
add_dependencies(pairs_tests copy_test_data)

# Let the tests know where the data folder is at runtime
target_compile_definitions(pairs_tests PRIVATE DATA_DIR="${CMAKE_CURRENT_BINARY_DIR}/data")

include(GoogleTest)
gtest_discover_tests(pairs_tests)
