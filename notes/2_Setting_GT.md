# 1. What Is Google Test?
**Google Test (GTest)** is a **C++ testing framework** created by google. It provides an easy way to write and run automated tests for C/C++ code

Think of it as the C++ version of:
- `pytest` for Python, or
- `JUnit` for Java

Its companion library, **Google Mock (GMock)**, adds mocking and faking functionality for dependencies - very useful in embedded development where hardware hardware access must be simulated

## Why GTest Works Well for Embedded Projects
Even though GTest is a C++ library designed for host testing, it's ideal for **testing embedded C/C++ code on PC**, because:
1. **You can compile your embedded C/C++ logic for the host.
   - Most "pure logic" code doesn't depend on hardware, so you can test it natively on Linux or macOS
2. **You get fast feedback**
   - Test compile and run in miliseconds
3. **You get structured reporting**
   - GTest outputs readable, colored, and machine-parsable results (for CI/CD).
4. **You can still test C code easily**
   - With `extern "C"` you can link your C modules inside C++ test files
5. **Mock make hardware simulation easy**
   - Using Google Mock or simple fake functions, you can simulate ADC, GPIO, or UART layers

# 2. Understanding the Project Structure
When we setup a test project like:
```bash
embedded_test_demo/
├── src/
│   └── math_utils.c
├── include/
│   └── math_utils.h
├── test/
│   └── test_math_utils.cpp
└── CMakeLists.txt
```
we're separating **production code** (the real firmware logic**) from **test code** (runs only on the PC)

## Explanation of Each Folder
| **Folder** | **Purpose**|
|------------|------------|
| `src/` | Your production C/C++ code - functions, modules, etc.|
| `include/` | Header files (API declarations) |
| `test/` | GTest source files - each corresponds to a teststed module |
| `CMakeLists.txt` | Build configuration (compiles both production and test code) |

**Best practice:** <br />
Keep production code "Firmware-safe" - no STL, no malloc, no floating point unless target allows it.<br />
Tests can use all C++ features, since they run on the host.

# 3. How GTest Is Build and Linked
Google Test is a normal C++ library, which you can either:
1. **Build from source (recommended for learning):**
```bash
git clone https://github.com/google/googletest.git
cd googletest
cmake -B build
cmake --build build
```

This creates static libraries:
- `libgtest.a`
- `libgtest_main.a`
2. **Or use it as submodule in your firmware repo:**
```bash
git submodule add https://github.com/google/googletest.git external/googletest
```
3. **Or use package managers:**
    e.g., `vcpkg`, `conan`, or `apt install libgtests-dev`

## What Happens Internally
When you compile your test program:
```bash
g++ test_math_utils.cpp src/math_utils.c -lgtest -lgtest_main -pthread -o test_binary
```
or more structured one
```bash
g++ test/test_math_utils.cpp src/math_utils.c \
    -I include \
    -I external/googletest/googletest/include \
    -L external/googletest/build/lib \
    -lgtest -lgtest_main -pthread \
    -o test_binary

```
- `src/math_utils.c` - your production code
- `test_math_utills.cpp` - your GTest code
- `libtest.a` - the GTest framework
- `-pthread` - required for GTest's internal concurrency
- `test_binary` - final executable you'll run

When you execute `./test_binary`, GTest:
1. Register all testd you defined
2. Runs them one by one
3. Reports results with summaries and colors

Example output
```css
[==========] Running 3 tests from 1 test suite.
[ RUN      ] MathUtils.AddsCorrectly
[       OK ] MathUtils.AddsCorrectly (0 ms)
[==========] 3 tests from 1 test suite (1 ms total)
[  PASSED  ] 3 tests.
```

# 3. Anatomy of a GTest
Let's look at what this test means:
```cpp
cpp

TEST(MathUtils, AddsCorrectly) {
    EXPECT_EX(add(2,3), 5);
}
```

## Breakdown
| **Part** | **Meaning** |
|----------|-------------|
| `TEST` | Defines a test. Each test belongs to a test suite (group) |
| `MathUtils`| Test suite name (usually the module or class being tested) |
| `AddsCorrectly` | Individual test name |
| `EXPECT_EQ(a,b)` | Asserts that `a == b`. If false, test fails but continues |

# 5. Assertions and Expectations
Google Test provides two major categories of checks:

| **Type** | **Example** | **Behavior** |
|----------|-------------|--------------|
| **Non-fatal (EXPECT_)** | `EXPECT_EQ(x,y)` | Logs a failure but continues the test |
| **Fatal (ASSERT_)** | `ASSERT_EQ(x,y)` | Stop the test immediately if failed | 

Use `EXPECT_*` when failure in one check doesn't break the rest, <br />
and `ASSERT_*` when the next lines depend on success

## Common Assertions:

| **Macro** | **Meaning** |
|-----------|-------------|
| `EXPECT_EQ(a, b)` | Equal |
| `EXPECT_NE(a, b)` | Not equal |
| `EXPECT_LT(a, b)` | Less than |
| `EXPECT_GT(a, b)` | Greater than |
| `EXPECT_TRUE(cond)` | Condition must be true |
| `EXPECT_FALSE(cond)` | Condition must be false |
| `EXPECT_NEAR(a, b, abs_err)` | Approximate equality (for floats) |

**Example:**
```cpp
cpp

TEST(MathUtils, HandlesFloatingPoint) {
    EXPECT_NEAR(divide(10, 3), 3.3333, 0.001);
}
```

# 6. Running Tests with CMake
## Why CMake?
CMake is a **meta build system** -- it generates platform-specific build files (like Makefiles). It's widely used in both **embedded** and **desktop** C/C++ projects.

With CMake, you can describe how to build your test target and easily integrate with CI

**Example `CMakeLists.txt`:**
```cmake
cmake

cmake_minimum_required(VERSION 3.14)
project(EmbeddedTestDemi C CXX)

#Include GoogleTest
add_subdirectory(external/googletest)

enable_testing()

# Add your production code
add_library(math_utils src/math_utils.c)
target_include_dirrectories(math_utils PUBLIC include)

# Add test executable
add_executable(run_tests test/test_math_utils.cpp)
target_link_libraries(run_tests PRIVATE math_utils gtest_main)

# Register with CTest
add_test(NAME MathUtilsTests COMMAND run_tests)
```

**Running**
```bash
cmake -B build
cmake --build build
ctest --test-dir build
```

# 7. How GTest Integrates with CI/CD
- **CI servers (GitHub Actions, GitLab CI, Jenkins)** can run GTest binaries and report success/failure
- GTest's output is **machine-readable (XML, JSON)**
- You can run `ctest --output-on-failure` in your CI job to print results wen tests fail

**Why this matters for embedded developers:**
You can test your code logic automatically in every commit, even without flasing a single MCU

# 8. Embedded-Specific Considerations

| **Constraint** | **Typical Problem** | **How to Handle** |
|---|---|---|
| MCU-only code | Uses registers like `GPIOA->ODR` | Wrap access in an abstraction layer (`gpio_write()`) and mock it|
| No malloc | GTest uses C++ heap internally | Tests run on host, so it's fine. Production code stays malloc-free |
| Limited floating-point | Host test can use double, target code stays fixed-point | Compare fixed-point logic in tests |