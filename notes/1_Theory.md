# 1. What Unit Testing Is (and Isn't)
## Definition
**Unit testing** is the practice of verifying that **the smallest testable parts (units)** of your software - usually **individual functions, classes, or modules** - works correctly in isolation from the rest of the system.
- In C/C++, a "unit" is often:
  - A **function** (in procedural code)
  - A **class** or **method** (in OOP code)
  - A **module** with a clear interface (e.g., a driver or HAL layer)

**Goal:** Find logical errors early, before integrating with other components

## What Unit Testing Is Not
It's **not** about testing the whole system or running on the real device.
- It's not about testing hardware (that's integration/ system testing)
- It's not simulation of timing or interrupts (those are integration-level concerns)
- It's about verifying your logic - algorithms, computations, state transitions, boundry conditions

## Analogy
Think of your firmware as a machine with many gears. Unit testing ensures each gear spins correctly **before** you assemble the full gearbox. Integration tests ensures the gears mesh properly **after** assembly

# 2. Why Unit Testing Matters in Embedded Project
Embedded developers often skip init testing because they think it's too "PC-oriented." But that's misconception - **unit testing is even more valuable in embedded:**

## Key benefits
### Safety and reliability
- Many embedded systems are used int critical environments (industrial, automotive, medical).
- Unit tests catch logic bugs early - long before they could cause real-world failures

### Confidence for refactoring
- When you modify firmware logic (e.g., optimize ISR code), tests confirm you didn't break the behavior
- This enables safe, iterative development - you can clean code without fear

### Faster debug loop
- Debugging on the real board is slow: flashing firmware, waiting for setup, checking outputs
- Host-based unit tests (using Google Test) run in miliseconds - dozens per second

### CI/CD and automation
- Unit tests integrate easily with **GitHub Actions, GitLab CI,** or **Jenkins**
- Every commit can automatically trigger all tests - catching regressions instantly

### Docummentation of intent
- Well-written tests describe **how the code is supposed to behave**
- Future developers (or you, six months later) can read tests to understand the expected outcomes

## Example: Why This Matters
```c
c

int calculate_pwm_duty(int temp) {
    if (temp < 20) return 0;
    if (temp > 100) return 100;
    return (temp - 20);
}
```
A single logic bug here could overheat a system
A unit test will instantly catch off-by -one or boundry issues:
```cpp
cpp

TEST(PWM, ClampsAtMax) {
    EXPECT_EQ(calculate_pwm_duty(120),100);
}
```
Without this, you might only find the bug after the board overheats durring field testing


# 3. Unit vs. Integration Testing
| Aspect | Unit Testing | Integration Testing|
|--------|--------------|--------------------|
| **Focus** | Single function/module | Multiple modules working ogether|
| **Scope** | Small, isolated | Larger systems |
| **Speed** | Very fast (ms) | Slower (seconds to minutes) |
| **Dependencies** | None (mocks/fakes) |Real hardware of full software stack |
| **Goal** | Verify logic, correctness | Verify module interaction |
| **Tools** | Google Test, CppTest, FakeIt | Hardware-in-loop setups, integration harnesses |

**Example:**
- **Unit test:** "Does `filetr_average()` computes correctly?"
- **Integration test:** "Does sensor data flow correctly through the ADC driver, filer, and UART output?"

# 4. On-Target vs. Host Testing
Embedded firmware can be tested **on the target** (the microcontroller itself) or **on the host** (PC/laptop). Each has proc and cons

| **Mode** | **Description** | **Pros** | **Cons** |
|----------|-----------------|----------|----------|
| **Host-based** | Compile code for Linux/ Windows/ macOS usingmocks | Fast, easy automation, full GTest support | Cannot test timing, peripherals, interrupts |
| **On-target** | Runs tests dirrectly on MCU (e.g., via UART or debugger) | Tests real hardware behaviour | Slow, harder to automate, limited tools |

In practice:
- Use **host-based unit tests** for logic-heavy code
- Use **integration tests** or **hardware-in-loop** for hardware validation

Example:
- Host test: Verify PID controller math
- On-target test: Verify that the PWM output pin actually toggles

# 5. Typical Embedded Unit Test Architecture
For embedded projects, you usually **separete production code from test code** cleanly.

Example directory
```bash
firmware/
├── src/
│   ├── driver.c
│   └── sensor.c
├── include/
│   ├── driver.h
│   └── sensor.h
└── test/
    ├── test_driver.cpp
    ├── test_sensor.cpp
    ├── mocks/
    │   └── mock_adc.cpp
```

## Architecture idea
```bash
┌──────────────────────────────┐
│  Application / Logic Layer   │ ← tested with GTest (host)
├──────────────────────────────┤
│  Hardware Abstraction Layer  │ ← mocked or faked in tests
├──────────────────────────────┤
│  MCU Peripherals (ADC, GPIO) │ ← not unit-tested, verified via integration
└──────────────────────────────┘
```
This design encourages **dependency inversion:** the logic layer depends on interfaces, not direct hardware