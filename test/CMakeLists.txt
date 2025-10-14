# Enable testing support
enable_testing()

# Download GoogleTest (if not installed system-wide)
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
  )
# Disable installation targets to speed up build
set(INSTALL_GTEST OFF)
FetchContent_MakeAvailable(googletest)

# Collect all test source files
file(GLOB TEST_SOURCES
    unit/*.cpp
    integration/*.cpp
)

# Create test executable
add_executable(unit_tests ${TEST_SOURCES})

# Link against firmware library and gtest
target_link_libraries(unit_tests
    thermostat_lib
    GTest::gtest_main
    GTest::gmock
)

# Add include paths for mocks
target_include_directories(unit_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/test/mocks
)


# Register with CTest
include(GoogleTest)
gtest_discover_tests(unit_tests)
