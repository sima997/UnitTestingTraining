# 8. Advanced Topics: TDD, Hardware Simulation, and Test Architecture Patterns

## 1. What "Advanced" Means in Embedded Testing
At this stage, you're moving from:
- "I can write unit tests" -> to
- "I can design firmware and test frameworks that evolves gracefully"

This includes:
- Using **TDD loops** for reliable feature delivery
- Simulating or mocking hardware interfaces
- Structuring test layers (unit, integration, system)
- Automating quality checks and regression testing
- Making tests part of your firmware architecture, not an afterthought

## 2. Test-Driven-Development (TDD) for Embedded Systems
### The Core Loop
1. **Write a test** (for desired behavior)
2. **Watch it fail**
3. **Implement minimal code** to make it pass
4. **Refactor** (clean up, optimize)
5. Repeat

### Benefits for Embedded Firmware
✅ Forces testable architecture <br/>
✅ Encourages modular design<br/>
✅ Reduces late-stage bugs<br/>
✅ Helps define behavior before touching hardware<br/>
✅ Enables parallel hardware/software development<br/>

### Example TDD Cycle (PID Controller)
#### Step 1 - Write the fist test
```cpp
cpp

TEST(PID, ZeroErrorProducesZeroOutput) {
    PID pid(1.0, 0.5, 0.1);
    float out = pid.compute(0.0f, 0.0f);
    EXPECT_FLOAT_EQ(out, 0.0f);
}
```
#### Step 2 - Build: fails(no PID class yet)

#### Step 3 - Implement minimum code
```cpp
cpp

class PID {
public:
    PID(float kp, float ki, float kd) {}
    float compute(float set, float meas) { return 0.0f; }
};
```
Test passes ✅

#### Step 4 - Add new test
```cpp
cpp

TEST(PID, ProportionalTermScalesWithError) {
    PID pid(1.0, 0.0, 0.0);
    EXPECT_FLOAT_EQ(pid.compute(10.0f, 5.0f), 5.0f);
}
```
Fails -> implement proportional logic -> passes -> refactor

### Embedded-Specific Adaptations
| **Challenge** | **TDD Adjustment** |
|---|---|
| Limited hardware access | Develop with simulated HAL |
| Timing constraints | Abstract time source (`ITimeProvider`) |
| I/O peripherals | Use fakes/mocks |
| Build constraints | Separate `firmware` and `test` targets |

## 3. Hardware Simulation and HAL Mocking
In embedded development, your biggest challenge is **hardware dependency**.<br/>
You can't test real sensor, ADCs, or UARTs on a PC -- but you can **simulate them.**

### Stretegy: Use Hardware Abstraction Layer (HAL)
Example abstraction:
```cpp
cpp

struct IAdc {
    virtual int read() = 0;
    virtual ~IAdc() = default;
};
```

### Production implementation:
```cpp
cpp

class RealAdc : public IAdc {
public:
    int read() override {return HAL_ADC_Read(); }
};
```

### Mock (for tests):
```cpp
cpp

class MockAdc : public IAdc {
public:
    MOCK_METHOD(int, read, (), (override));
};
```

### Test logic:
```cpp

TEST(Sensor, UsesAdcValue) {
    MockAdc adc;
    EXPECT_CALL(adc, read()).WillOnce(Return(512));

    Sensor sensor(&adc);
    EXPECT_NEAR(sensor.readTemp(), 25.0, 0.5);
}
```

✅ Allows host-side testing<br/>
✅ No dependency on STM32 HAL or physical ADC<br/>
✅ 100% deterministic behavior<br/>

## 4. Simulating Time and Interrupts
### Abstract Time Source
```cpp
cpp

struct IClock {
    virtual uint32_t millis() = 0;
};
```
- Real implementation: returns `HAL_GetTick();`
- Fake implementation: controlled manually in tests

```cpp
cpp

class FakeClock : public IClock {
public:
    uint32_t now = 0;
    uint32_t millis() override { return now; }
};
```
Now your timing logic becomes testable:
```cpp
cpp

FakeClock clock;
TaskScheduler scheduler(&clock);
clock.now = 100;
scheduler.tick()
EXPECT_EQ(...);
```
No delays, no sleeps, no flakiness.

## 5. Simulating Peripheral Drivers
Simulate peripheral via **fakes**:
| **Peripheral** | **Fake Behavior** | **Benefit** |
|---|---|---|
| UART | Buffered sedn/receive | Verify protocol framing |
| EEPROM | In-RAM map | Test persistence |
| SPI sensor | Deterministic values | Check calibration |
| GPIO | Boolean state map | Verify pin toggling |

Example:
```cpp
cpp

class FakeGpio {
public:
    std::unordered_map<int, bool> pins;
    void write(int pin, bool val) { pins[pin] = val; }
    bool read(int pin) const { return pins.at(pin); }
};
```

## 6. Using Simulators for Hardware-In-Loop (HIL)
If your logic strongly depends on MCU peripherals, consider **hardware simulators**:
- **QEMU** - Emulates many ARM cores (Cortex-M3/M4/M7)
- **Renode** - Simulates entire SoC and peripherals
- **Simulink/ModelSim** - for algorithmic verification (less common for C)

These tools can:<br/>
✅ run compiled firmware binaries,<br/>
✅ provide virtual UARTs, timers, and interrupts,<br/>
✅ run automated GTest or Python-based integration scripts.<br/>

## 7. Layered Test Architecture
Think of your tests as **layers of defense:**
| **Layer** | **Scope** | **Example Framework** | **Where** |
|---|---|---|---|
| **Unit Test** | Isolated functions/classes | Google Test | Host |
| **Integration Test** | Modules together, faked peripherals | GTest + Fakes | Host |
| **Hardware-int-the-Loop | Real peripherals, full stack | Unity, Robot Framework | Target |
| **System/Acceptance** | Entire device + scripts | pytest, Robot | CI + lab |

This **pyramid** approach ensures:
- Fast feedback at top layers
- Fewer but more expensive tests at the bottom

## 8. Test Archiecture for Real Projects
A scalable directory structure:
```bash
project_root/
├── src/
│   ├── motor.c
│   ├── sensor.c
│   └── ...
├── include/
│   └── motor.h
├── test/
│   ├── unit/
│   │   ├── test_motor.cpp
│   │   ├── test_sensor.cpp
│   │   └── ...
│   ├── integration/
│   │   ├── test_motor_sensor.cpp
│   │   └── ...
│   └── mocks/
│       ├── mock_gpio.h
│       └── mock_adc.h
├── cmake/
│   ├── toolchains/
│   └── modules/
└── CMakeLists.txt
```
Key goals:
- Separation of production vs. test code
- Reusable mock/fake libraries
- One-click test execution (`ctest`)

## 9. Property-Based Testing
You can go beyond example-based tests using **property-based testing** -- verify general properties over many randomized inputs.

For example (pseudo-C++):
```cpp
cpp

for (int input = 0; input < 1000; ++input) {
    EXPECT_GE(clamp_pwm(input), 0);
    EXPECT_LE(clamp_pwm(input), 100);
}
```
This approach helps find corner cases you didn't think of manually.

Libraries like **RapidCheck** or **Catch2's generators** can help (Google Test can integrate with them).

## 10. Regression & Golden Master Testing
When testing complex DSP or filering algorithms, outputs are often numeric arrays.<br/>
Use **golden master tests** to compare against known-good outputs.
```cpp
cpp

std::vector<float> expected = load_csv("ref/filter_output.csv");
std::vector<float> actual = run_filter(input);
EXPECT_THAT(actual, ::testing::Pointwise(FloatNear(1e-3), expected));
```

Whenever you change an algorithm intentionally, regenerate golden data.

## 11. Continous Quality Loop
Integrate your entire testing stack into a **quality automation pipeline**.
```
Commit → Build → Unit Tests → Integration Tests → Coverage → Static Analysis → Flash Target → HIL Tests → Report
```

You can orchestrate this using:
- **CMake + CTest**
- **GitHub Actions / GitLab CI**
- **Docker containers** for consistent toolchains
- **Python test runners** (pytest) for higher-level automation

## 12. Parallel Test Execution
Google Test can run tests in parallel using CTest:
```bash
ctest -j8 --output-on-failure
```
Great for large codebases -- cuts test time from minutes to seconds.

## 13. Refactoring for Testability
If you find something "untestable," it's a code smell.

Common refactors:
| **Smell** | **Refactor** |
|---|---|
| Hardcoded `HAL_` calls | Abstract behind interfaces |
| Global variables | Use dependency injection |
| Static state | Replace with context object |
| ISR logic mixed with tasks | Separate ISR handler logic |
| Inline computation | Extract pure functions|

Result: your code becomes cleaner, more modular, and easier to reason about.

## 14. Test Metrics Beyond Coverage
| **Metric** | **What it means** |
|---|---|
|**Mutation Score** | % of injected faults caught by tests |
| **Flakiness Rate** | % of inconsistent test outcomes |
| **Execution Time** | Total CI test runtime |
| **Defect Detection Rate** | Bugs caught pre-release |
| **Change Failure Rate** | CI failures per commit |

Focusing on mutation coverage (via tools like Mull) gives a true picture of test strength

## 15. Culture of Testing in Embedded Teams
Testing isn't just a framework -- it's a team culture

Encourage:
- "No features without a test"
- "Fix a bug -> add a test reproducing it first"
- "Tests are code; refactor them too"
- "Merge blocked if tests fail"

