# 1. The Core Problem: Hardware Coupling
Embedded firmware often depends directly on hardware:
```c
c

uint16_t get_adc_value(uint8_t ch) {
    return *(volatile uint16_t*)(ADC_BASE + ch * 2); // direct register read
}
```
Or slightly abstracted through HAL:
```c
c

uint16_t get_adc_value(uint8_t ch) {
    return HAL_ADC_Read(ch);
}
```
*But here's the problem:*<br/>
You can't run these functions on your PC. They access memmory-mapped registers or device drivers that don't exist outside the MCU.

To test your higher-level code **without** touching real hardware, you must **simulate or replace** these dependencies.

That's what **mocking** is about.

# 2. What "Mocking" Actually Means
In testing theory (coined by Martin Fowler), there are several related concepts -- collectively called **test doubles:**

| **Type** | **Description** | **Example Use** |
|---|---|---|
| **Dummy** | Placeholder object, never used | `NULL` pointers passed to fill parameters |
| **Stub** | Returns fixed values | Return fake ADC data |
| **Fake** | Simple but functional implementation | Software simulation of EEPROM |
| **Spy** | Records calls and parameters | Track GPIO write operations |
| **Mock** | Programmable object with expectations | Verify a function was called with specific arguments |

Google Mock supports **mock** and **fakes** very naturally, but even in pure C, you can use stubs or function-pointer redirection to achieve similar isolation.

# 3. Why Mocks Are Critical for Embedded Testing
In embedded development, **hardware access** is:
- slow
- nondeterministic
- unavailable on the host

Mock solve this by:
- allowing the **same code** to compile and run on the PC
- providing **predictable inputs** (no ADC noise, no UART delays)
- enabling **assertions about behavior** ("Did the driver write the correct GPIO pin?")

This means you can test **control logic, error handling, data filtering**, and **timing algorithms** without having the MCU plugged in.

# 4. Levels of Abstraction - Where to Mock
You can mock at various abstraction levels, depending on how your firmware is structured:
```css
┌───────────────────────────────┐
│ Application Logic (e.g. PID)  │  ← pure C tests (no mocks)
├───────────────────────────────┤
│ Drivers (e.g. Sensor, Motor)  │  ← mock hardware interfaces (ADC, GPIO)
├───────────────────────────────┤
│ HAL / BSP Layer (STM32 HAL)   │  ← stub or fake functions
├───────────────────────────────┤
│ Hardware Registers / Periph.  │  ← not tested (integration only)
└───────────────────────────────┘
```
Most of your mocks will replace **driver-level** dependencies, not registers directly.

# 5. Example: Mocking an ADC Read Function
Let's say we have this production code:
```c
c

// sensor.c
#include "sensor.h"
#include "hal_adc.h"

int read_sensor(void) {
    int raw = hal_adc_read(0);
    return (raw > 1000) ? 1000 : raw;
}
```

On a real MCU, `hal_adc_read()` talks to hardware.<br/>
But in a unit test, we'll **mock** this function to simulate the ADC.

## Option 1: Pure C "Fake" (Function Pointer Injection)
Refactor slightly:
```c
c

//sensor.h
typedef int (*adc_read_fn)(int channel);

int read_sensor(adc_read_fn read_adc);
```

Then:
```c
c

// sensor.c
#include "sensor.h"

int read_sensor(adc_read_fn read_adc) {
    int raw = read_adc(0);
    return (raw > 1000) ? 1000 : raw;
}
```
Now in the test:
```cpp
cpp

int fake_adc(int ch) {
    (void)ch;
    return 1200;
}

TEST(Sensor, ClampsTo1000) {
    EXPECT_EQ(read_sensor(fake_adc), 1000);
}
```
This:
- Works entirely in C
- No dependency on Google Mock
- Fully testable on host

## Option 2: Using Google Mock (C++) 
If your firmware uses C++ or can be linked to C++ code, you can use Google Mock directly.
```cpp
cpp

#include "gmock/gmock.h"
using ::testing::Return;

class MockHAL {
public:
    MOCK_METHOD(int, read_adc, (int ch));
};

extern "C" {
    #include "sensor.h"
}

TEST(Sensor, UsedAdcCorrectly) {
    MockHAL hal;
    EXPECT_CALL(hal, read_adc(0)).WillOnce(Return(800));
    EXPECT_EQ(read_sensor([&](int ch){ return hal.read_adc(ch); }), 800);
}
```
You are using a **lambda adapter** to inject the mock's method into the C function interface

## Option 3: Link-Time Substitution (C only)
If you can't change the function signature (e.g., legacy HAL), you can **override** hardware functions at link time:

**Production:**
```c
c

int hal_adc_read(int channel) {
    // talks to real hardware
}
```

**Test:**
```c
c

int hal_adc_read(int channel) {
    (void)channel;
    return 800; // test double
}
```
When you link the test binary, it picks the test version instead of te real one (because both symbols have the same name, and the linker uses the one provided in the test object file).

*Pros:*
- No changes to production code

*Cons:*
- Requires careful build configuration
- Can cause confusion if multiple versions exist

# 6. Behavioral Verification vs. State Verification
Two main testing styles:
| **Style**| **What It Checks** | **Example** |
|---|---|---|
| **State verification | Output correctness | `EXPECT_EQ(temp, 20)` |
| **Behavioral verification** | Interaction correctness | "Did we call GPIO_SetPin()?" |

Mocks are mainly for **behavioral verification**

Example:
```cpp
cpp

EXPECT_CALL(gpio, write(GPIO_LED, true));
turn_led_on();
```

This ensures your code **called the right function with the right parameters** - not just produced the right result.

# 7. Mocking GPIO, I2C, SPI, UART, etc.
You can abstract almost any peripheral with an interface:

## GPIO Example
```c
c

typedef void (*gpio_write_fn)(int pin, bool state);
void led_control(gpio_write_fn gpio_write, bool on);
```

In test:
```cpp
cpp

int last_pin;
bool last_state;
void fake_gpio_write(int pin,bool state) {
    last_pin = pin;
    last_state = state;
}

TEST(LedControl, TurnsLedOn) {
    led_control(fake_gpio_write, true);
    EXPECT_TRUE(last_state);
}
```

## I2C Example (with C++)
```cpp
cpp

class MockI2C {
public:
    MOCK_METHOD(bool, write_reg, (uint8_t addr, uint8_t reg, uint9_t data));    
};

TEST(DeviceDriver, WritesToRegister) {
    MockI2C i2c;
    EXPECT_CALL(i2c, write_reg(0x50, 0x10, 0xFF)).WillOnce(Return(true));
    DeviceDriver drv(&i2c);
    EXPECT_TRUE(drv.init());
}
```

# 8. When to Mock and When Not To

| **Situation** | **Use Mocks?** | **Why** |
|---|---|---|
| Pure math/logic functions | ❌ | Mocks add no value |
| Interfacing with peripherals | ✅ | Replace hardware dependency |
| Communicating with HAL or RTOS | ✅ | Simulate behavior deterministically |
| Integration between modules | ⚠️ | Prefer integration tests instead |
| Timing-sensitive/ISR code | ❌ | Hard to simulate accurately |

Mocks are idealwhen the module:
- calls out other components
- depends on inputs from the envinroment
- needs predictable outcomes for tests

# 9. Organizing Mocks
Recomended structure
```bash
project/
├── src/
│   ├── sensor.c
│   ├── motor.c
│   └── hal_gpio.c
├── include/
│   ├── sensor.h
│   └── hal_gpio.h
└── test/
    ├── mocks/
    │   ├── mock_gpio.cpp
    │   └── mock_adc.cpp
    ├── test_sensor.cpp
    └── test_motor.cpp
```
Keep mocks in dedicated folder, and keep them simple -- they are test helpers, not part of production.

# 10. Embedded Design Patterns for Mockable Code
To make mocking easy, follow these patterns:
| **Pattern** | **Description** | **Benefit** |
|---|---|---|
| **Function-pointer injection** | Pass hardware functions as arguments | Works in C, no C++ needed |
| **Abstract interface (C++ only)** | Virtual base class for hardware | Works perfectly with GMock |
| **Compile-time replacement** | Use `#ifdef TESTING` to swap implementations | Simple but brittle |
| **Link-time override** | Provide fake function in test build | Powerful, minimal code changes |

# 11. Key Takeways
| **Concept** | **Summary** |
|---|---|
| **Mock replace hardware** | You simulate I/O and verify logic |
| **Test doubles ≠ hardware** | They don't emulate, they simulate |
| **Dependency injection** | Enables flexibility and testability |
| **Behavior verification** | Check that correct calls were made |
| **Don't overuse mocks** | Use onlu when real dependencies can't be isolated |

# 12. Practical Rule of Thumb
"If your code touches hardware registers, mock it. <br/>
If your code manipulates data, test it directly."