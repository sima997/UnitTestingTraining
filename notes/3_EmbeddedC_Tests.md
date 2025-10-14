# 1. The Core Challenge
Most embedded firmware is written in **C**, not C++ <br />
However, **Google Test is C++ ony** - so how do we make them work together?

The solution:
Use **C++ as the test harness** (the test code), but compile your **firmware C code** as usual. <br/>
C++ can call C functions directly - as long as you use the `extern "C"` mechanism.

This allows you to:
- test unmodified C firmware logic
- keep your production code simple and portable
- and use all the expresive power of Google Test for writing tests

# 2. The "Host Testing" Model for Embedded C
Let's recall that embedded C code often depends on **hardware** - registers, peripherals, interrupts, etc.<br/>
But for **unit testing**, we want to isolate the **pure logic** that can run on any CPU.

So, in practice:
| **Type of Code** | **Where You Test It** | **Notes** |
|---|---|---|
| **Hardware-independent logic** (filters, PID, CRC, parsing, etc.) | Host (with GTest) | Pure C testing, no MCU |
| **Hardware-dependent code** (GPIO, ADC, SPI, etc.) | Mocked or replaced with fake functions | GTest simulates their behavior |
| **Low-level register manipulation** | On-target only | Out of scope for GTest |

**Key idea:**<br/>
Split your code into **logic (testble)** and **hardware access (mockable)** layers.

# 3. The `extern "C"` Bridge
C and C++ use different linkage naming conventions - the comiler encodes function names differently ("name mangling")<br/>
If you want a C++ test file to link against C code, you need to tell the compiler:<br/>
    "These functions have C linkage - don't mangle their names"<br/>
That's what `extern "C"` does.

**Example**
```c
c

// sensor_driver.h
#ifndef SENSOR_DRIVER_H
#define SENSOR_DRIVER_H

int read_sensor(int raw);

#endif
```

```c
c

// sensor_driver.c
#include "sensor_driver.h"

int read_sensor(int raw) {
    if (raw < 0) return 0;
    if (raw > 1000) return 1000;
    return raw;
}
```
Now in your test file:
```cpp
cpp

// test_sensor_driver.cpp
extern "C" {
    #include "sensor_driver.h" // C headers must go inside extern "C"
}

#include "gtest/gtest.h"

TEST(SensorDriver, ClampsHighValues) {
    EXPECT_EQ(read_sensor(1200), 1000);
}

TEST(SensorDriver, ClampsLowValues) {
    EXPECT_EQ(read_sensor(-50), 0);
}
```
You’re not changing the C code — you’re just wrapping the include for linkage.

# 4. Linking C Modules into the C++ Test Binary
When you compile your test executable, you can mix `.c` and `.cpp` files freely:

```bash
g++ test_sensor_driver.cpp src/sensor_driver.c -lgtest -lgtest_main -pthread -o run_tests
```
CMake handles this automatically when you link your test target with the `.c` sources:

```cmake
cmake

add_executable(run_tests
    test/test_sensor_driver.cpp
    src/sensor_driver.c
)
target_link_libraries(run_tests gtest_main)
```
At link time, everything comes together into a single executable that you can run on your PC.

# 5. Testing Pure Functiond - the Best Starting Point
Start with **"pure" functions** - those that:
- take inputs
- produce outputs
- have no side effects (don't access hardware or global state)

They are deterministic and easy to test:

**Example: CRC, math utillities, conversions**
```c
c

uint16_t crc16(uint8_t* data, size_t len);
float celsius_to_farenheit(float c);
uint8_t map_value(uint8_t x, uint8_t in_min, uint8_t in_max, uint8_t out_min, uint8_t out_max);
```

For each, you can write tests like:
```cpp
cpp

TEST(MathUtils, MapValueCorrectly) {
    EXPECT_EQ(map_value(50, 0, 100, 0, 255), 127);
}
```
You can get full coverage with no mocks, no fake hardware, no `#ifdefs`.<br/>
This gives you early confidence and teaches you how to structure tests.

# 6. Handling State, Globals, and Side Effects
Many embedded modules use **static variables** or **globals** to store state:
```c
c

static int last_value = 0;

int filter(int input) {
    last_value = (last_value + input) / 2;
    return last_value;
}
```

This is okay - but unit test must ensure **isolation**<br/>
Tests shouldn't interfere with each other.

**Solutions**
1. **Reset state before each test**
    ```cpp
    cpp

    extern "C" void reset filter state(); // expose a reset API
    ```
2. **Use a fixture in GTest**
    ```cpp
    cpp

    class FilterTest: public ::testing::Test {
    protected:
        void SetUp() override { reset_filter_state(); }
    };
    ```
   - `::testing::Test`
     - This is the **base class** provided by Google Test for writing **test fixtures***
     - The leading `::` just means it's in the global namespace (so it refers to `testing::Test`, not something local)
     - A class that **inherits from** `::testing::Test` can define setup and teardown code that runs **before and after each test** in that fixture.
   - **What is a test fixture?**
     - A **fixture** is a class that defines a common envinronment for multiple tests. It's useful when several tests share the same setup (e.g., initializing some state, allocating resouces, etc.)
     - The `SetUp()` method is **called automatically before each test** that uses this fixture.
     - You can also override `TearDown()` to clean up after each test

   - **How it's used**
        ```cpp
        cpp

        TEST_F(FilterTest, HandlesZeroInput) {
        EXPECT_EQ(filter(0), 0);
        }

        TEST_F(FilterTest, HandlesPositiveInput) {
            EXPECT_GT(filter(10), 0);
        }
        ```

        Here:
        - `TEST_F` (F = Fixture) tells gtest to use the `FilterTest` fixture
        - Each `TEST_F` will:
        1.  Construct a fresh `FilterTest` object
        2.  Call `SetUp()`
        3.  Run the test body
        4.  Call `TearDown()`
        5.  Destroy the fixture
    
3. **Minimize static state**
   - Prefer passing context structs or handles (`filter_t*`) to a functions
   - This makes testing and concurent use much easier

# 7. Testing Edge Cases and Boundaries
Embedded logic often fails at **boundries:** max ADC values, 0 inputs, overflows, signed/unsigned conversions.

Testing these is essential.

Example:
```c
c

uint16_t scale_sensor(uint16_t raw) {
    return (raw > 1023) ? 1023 : raw;
}
```

Test all ege cases explicitly:
```cpp
cpp

TEST(SensorDriver, ClampHighValues) { EXPECT_EQ(scale_sensor(2000), 1023)}
TEST(SensorDriver, AcceptsMaxValue) { EXPECT_EQ(scale_sensor(1023), 1023); }
TEST(SensorDriver, HandlesZero) { EXPECT_EQ(scale_sensor(0), 0); }
```

## Why This Matters
- These boundaries often cause overflow or misbehavior on target hardware
- Testing them on host prevents subtle runtime bugs later.

# 8. Testable Design Principles for C Firmware
The best way to make C code easy to test is to **design for testability**. <br/>
You don't have to use object-oriented patterns - just apply modular thinking

## Key principles:
| **Principle** | **Explanation** | **Embedded Example** |
|---|---|---|
| **Single Resposibility** | Each module does one thing | `temp_sensor.c` shouldn't also control PWM |
| **Dependency injection** | Pass dependecies as function pointers or structs | Pass `read_adc()` as a callback |
| **Minimize Globals** | Avoid shared state | Store configuration in a `struct` passed to a functions |
| **Stateless Functions** | Prefer pure logic | CRC, conversion, scaling - ideal for tests |
| **Separation of Concerns** | Isolate hardware access from logic | `hal_adc_read()` separate from `sensor_filter()` |

## Example: Refactor for Testability
### Before
```c
c

int get_voltage(void) {
    return read_adc_channel(3) * 3;
}
```

Hard to test - depends on hardware ADC

### After
```c
c

int get_voltage(int (*adc_read)(int ch)) {
    return adc_read(3) * 3;
}
```

Now you cn test it by passing a **fake ADC function:**
```cpp
cpp

int fake_adc(int ch) {return 100; }

TEST(SensorDriver, UsesFakeADC) {
    EXPECT_EQ(get_voltage(fake_adc), 300);
}
```
You just made the function testable, without changing its behavior.

# 9. Organizing Tests for C Modules
A good structure keeps tests clean and dicoverable:
```css
project/
├── src/
│   ├── filter.c
│   └── pid.c
├── include/
│   ├── filter.h
│   └── pid.h
└── test/
    ├── test_filter.cpp
    ├── test_pid.cpp
    └── mocks/
```

Each module gets its own test file:
- `test_filter.cpp` -> tests `filter.c`
- `test_pid.cpp` -> tests `pid.c`
Keep tests **small and focused** -- 5-10 tests per file is a good start.<br/>
Yo can always group related tests into **test suites** (e.g., `TEST(Filter, HandlesSaturation)`)

# 10. Compiling and Running
To compile mixed C/C++ code:
```bash
g++ test/test_sensor_driver.cpp src/sensor_driver.c -lgtest -lgtest_main -pthread -o run_tests
```

To automate:
```bash
ctest --output-on-failure
```

To measure code coverage (optional):
```bash
gcovr -r . --html-details coverage.html
```

# 11. Common Pitfalls (and Fixes)
| **Probem** | **Cause** | **Fix** |
|---|---|---|
| **Linker errors: undefined reference** | Forgot `extern "C"` around C headers | Wrap your `#include` statements |
| **Conflicting function signatures** | Declares as C++ functions by mistake | Use plain C headers (`.h`, not `.hpp`) |
| **Global/static interference** | Tests affect each other | Reset state in fixtures |
| **Test crash** | Using uninitialized mocks/fakes | Initialize all test doubles properly |
| **Compiler errors with `g++` | Missing `-std=c++17` or similar flag | Add `set(CMAKE_CXX_STANDARD 17)` in CMake |

# 12. Key Takeaways
| **Concept** | **Importance**|
|---|---|
| `extern "C"` | Connect C code to C++ tests |
| Pure functions | The easiest and cleanest to test |
| Separation of logic vs hardware | Enables host-side testing |
| Dependency injection | Replaces hardware calls with fakes |
| Isolation | Each test runs indepently |
| Boundries | Test all edge cases |