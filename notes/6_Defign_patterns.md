# 1. Why Test Design Matters
Poorly written tests can:
- break often
- give false confidence
- become inmaintainable

Good tests, on the other hand:
- isolate logic precisely
- are readable like documentation
- fail for the right reason
- and stay stable over time

"A good test suite is like a safety net - invisible when you fly, but saves you when you fall"

# 2. The "AAA" Pattern (Arrange - Act - Assert)
Every test should follow the **AAA structure:**
| **Step** | **What you do** | **Example** |
|---|---|---|
| **Arrange** | Setup the test state | Initialize variables, mocks, or inputs |
| **Act** | Executes the code under test | Call the function |
| **Assert** | Verify outcomes | Use EXPECT/ASSERT macros |

**Example**
```cpp
cpp

TEST(Temperature, ConvertsRawToCelsius) {
    // Arrange
    int raw = 512;

    // Act
    float temp = adc_to_celsius(raw);

    // Assert
    EXPECT_NEAR(temp, 25.0, 0.5);
}
```
- Easy to read
- Each step has a single responsibility
- Clearly communicates the test intent

# 3. Naming Conventions
Consistent test names make large test suites manageable.

**Pattern:**
```c
TEST(<ModuleName>, <Condition_ExpectedBehavior>)
```

Examples:
```cpp
cpp
TEST(PIDController, ReturnsZeroWhenErrorIsZero)
TEST(UartDriver, SendsDataWhenBufferIsReady)
TEST(SensorFilter, ClampsOutputAboveThreshold)
```

Guidelines:
- Use behavioral descriptions, not implementation details
- Avoid vague names like `TEST(Main, Test1)`

# 4. One Assertion Rule (Mostly)
Each test should ideally check **one logical behavior**

Bad:
```cpp
cpp

TEST(PID, OutputRange) {
    EXPECT_GE(out, 0);
    EXPECT_LE(out, 100);
    EXPECT_TRUE(flag);
}
```

Good:
```cpp
cpp

TEST(PID, OutputClampedAtZero) { EXPECT_EQ(calc_pid(-10), 0); }
TEST(PID, OutputClampedAtMax) { EXPECT_EQ(calc_pid(200), 100); }
```
✅ Easier to diagnose failures<br/>
✅ Cleaner failure messages<br/>
✅ Easier coverage tracking

# 5. Use `EXPECT_*` vs. `ASSERT_*` Wisely

| **Macro** | **Behavior** | **When to Use** |
|---|---|---|
| `EXPECT_*` | Non-fatal: test continues | Multiple checks in one test |
| `ASSERT_*` | Fatal: stops current test | Precondition failures |

Example:
```cpp
cpp

ASSERT_NE(ptr, nullptr); // Stop if setup failed
EXPECT_EQ(result, 42); // Proceed with other checks
```

# 6. Test Fixtures - Reusable Setup
When multiple tests share common setup data, use a **fixture**
```cpp
cpp

class MotorTest : public ::testing::Test {
protected:
    void SetUp() override {
        duty = 0;
    }
    int duty;
};

TEST_F(MotorTest, StartAtZeroDuty) {
    EXPECT_EQ(duty,0);
}

TEST_F(MotorTest, CanIncreaseDuty) {
    duty = 50;
    EXPECT_EQ(duty, 50);
}
```

Benefits:
✅ Reduces duplication
✅ Keeps tests readable
✅ Can initialize mocks or fake devices once per test case

# 7. Behavior Verification with Mocks
For code that calls other modules or HALs, verify interactions, not just outcomes

Example:
```cpp
cpp

class MockGPIO {
public:
    MOCK_METHOD(void, write, (int pin, bool state));
};

TEST(Led, TurnsOnLedWhenTempHigh) {
    MockGPIO gpio;
    EXPECT_CALL(gpio, write(GPIO_LED, true));

    led_control(&gpio, 80); // should turn on LED
}
```

This ensures:
- The **correct function** was called
- Whith the **correct arguments**
- At the **right time**

# 8. Keep Tests Fast and Deterministic**
Unit tests should be:
- **Fast** (<10 ms each)
- **Repeatable**
- **Independent of order**

Avoid:
❌ delays (sleep, HAL_Delay)
❌ random numbers
❌ hardware access

If timing matters, simulate time logically
```cpp
simulate_tick(10); // instead of HAL_Delay(10)
```
# 9. Test Data Coverage
Don't just write "happy path" tests<br/>
Sistematically cover:
| **Case Type** | **Descriptio** | **Example** |
|---|---|---|
| **Nominal** | Expected input range | `adc=512 -> 25°C` |
| **Boundry** | Edge of valid range | `adc=0`,`adc=1023` |
| **Error** | Invalid or missing input | `adc=-1` |
| **Stress** | Large or repeater input | filter behavior on noise burst |

In embedded systems, boundry conditions (overflow, saturation, timeouts) are where most bugs hide.

# 10. Continous Integration (CI) Testing
Run your tests automatically on every commit
## Example with CMake + GitHub Actions
```yaml
yaml

name: build-and-test
on: [push, pull_request]
jobs:
    test:
        runs-on: ubuntu-latest
        steps:
            - uses: actions/checkout@v4
            - name: Configure
              run: cmake -S . -B build -DUNIT_TEST=ON
            - name: Build
              run: cmake --build build
            - name: Run tests
              run: ctest --output-on-failure
```
Benefits: <br/>
✅ Immediate feedback on <br/>
✅ Enforces quality before merge<br/>
✅ Prevents “works on my machine” issues

# 11. Common Pitfalls to Avoid
| **Anti-pattern** | **why it's bad** | **Fix** |
|---|---|---|
| **Testing private internals** | Tight coupling, fragile | Test via public API |
| **Test depend on each other** | Order-sensitive failures | Reset state in each test |
| **Long test setup** | Slows suite | Use fixtures or fakes |
| **Duplicated logic in tests** | Hard to maintain | Extract helpers |
| **Tests for trivial code** | Adds noise | Focus on critical logic |
| **Mocks for everything** | Overengineering | Mock only external dependencies |


# 12. Test Maintenance Patterns
## Pattern 1 - Golden Master Tests
Store expected outputs for complex algorithms (e.g., filters)
Compare computed results against reference files

## Pattern 2 - Parametrized Tests
Run the same logic with multiple inputs:
```cpp
cpp

class PWMParamTest : public ::testing::TestWithParam<int> {};
TEST_P(PWMParamTest,ClampsToRange) {
    int duty = GetParam();
    EXPECT_GE(clamp_pwm(duty), 0);
    EXPECT_LE(clamp_pwm(duty), 100);
}
INSTANTIATE_TEST_SUITE_P(PWMValues, PWMParamTest,
                        ::testing::Values(-10, 0, 50, 120));
```

## Pattern 3 - Test Helpers
Use small utility functions to create mocks or common setups.

# 13. Test Philosophy for Embedded Firmware
"Test logic, not hardware"

- Hardware validation happens on the board (integration or system tests)
- Unit tests verify your **thinking, logic,** and **control flow**
- The earlier a bug is caught, the cheaper it is to fix

# 14. Measuring Covergae
Use coverage tools (like `gcov`, `lcov`) to visualize which lines or branches are tested.

Typical goals for embedded code:
- **Line coverage:** 80%
- **Branch coverage:** 70%+
- Exclude hardware and startup code

You'll learn more from the **untested 20%** than from the 80% that's already covered