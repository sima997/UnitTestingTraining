# 1. Why Testability Is Mostly About Architecture
Most embedded engineers don't struggle with unit testing because they don't know Google Test -- they struggle because their code **isn't structured to be testable**.

Example of untestable code:
```c
c

void motor_control(void) {
    int adc = read_adc(0);
    int temp = adc_to_temp(adc);
    if (temp > 70) {
        GPIOA->BSRR = (1 << 5); // Turn on cooling fan
    }
}
```
You can't run this on PC:
- It access hardware registers directly
- It mixes logic and hardware in the same function
To test this, you'd have to run on the MCU (slow) -- or refactor the architecture

# 2. The core Design Principle: Separation of Concerns
Break code into layers where each has **a single responsibility**
```css
┌─────────────────────────────┐
│  Application Logic Layer    │  ← Pure functions (testable on host)
├─────────────────────────────┤
│  Hardware Abstraction Layer │  ← Interfaces to peripherals (mocked)
├─────────────────────────────┤
│  MCU Peripheral Layer       │  ← Actual hardware drivers
└─────────────────────────────┘
```

### Benefits:
- Unit tests target the logic layer
- HAL can be mocked or replaced
- Hardware-specific code stays isolated

# 3. The "Three-Layer" Embedded Architecture
## Layer 1 - Hardware Abstraction Layer (HAL)
- Wraps vendor drivers (like STM32 HAL, ESP-IDF, etc.)
- Defines minimal, consistent interfaces (e.g., `hal_gpio_write(pin, val)`)
- Can be reimplemented for host builds with mocks or stubs

## Layer 2 - Driver or Service Layer 
- Combines HAL calls into reusable services (e.g., `temperature_sensor_read()`)
- Should depend only on HAL, not hardware
- Easy to mock in tests

## Layer 3 - Application Logic
- Contains your state machines, algorithms, or control loops
- Depends on interfaces, not on HAL or hardware
- Pure logic => 100% testable

# 4. Example Refactor: From Untestable to Testable
## Original (untestable)
```c
c

void fan_control(void) {
    if (HAL_ADC_Read(0) > 3000) {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    }
}
```

## Refactored (testable)
```c
c

// fan.h
typedef struct {
    int (*read_temp)(void);
    void (*set_fan)(bool on);
} fan_if_t;

void fan_control(fan_if_t *iface);
```
```c
c

void fan_control(fan_if_t *iface) {
    int temp = iface->read_temp();
    iface->set_fan(temp > 70);
}
```
Now, in test code:
```cpp
cpp

int fake_temp = 75;
bool fan_state = false;

int fake_read_temp(void) { return fake_temp; }
void fake_set_fan(bool on) {fan_state = on; }

TEST(FanControl, TurnsFanOver70) {
    fan_if_t f = { fake_read_temp, fake_set_fan };
    fan_control(&f);
    EXPECT_TRUE(fan_state);
}
```
This code is:
- Fully testable on PC
- No HAL dependency
- Clear separation between logic and I/O

# 5. Depencency Injection (DI)
**Dependency Injection** means:<br/>
    Instead of a function creating or calling a dependency itself,<br/>
    you pass that dependency in from outside.<br/>
This is the most powerful tool for embedded testability

## Without DI:
```c
c

void sensor_update(void) {
    int val = hal_adc_read(0);
    process_sensor(val);
}
```

## With DI:
```c
c

void sensor_update(int (*adc_read)(int)) {
    int val = adc_read(0);
    process_sensor(val);
}
```
Now, you can inject a mock or fake function in tests

# 6. Interfaces and Abstraction in C++
If your firmware uses C++, you can formalize the abstraction with interfaces:
```cpp
cpp

class IADC {
public:
    virtual int read(int channel) = 0;
    virtual ~IADC() = default;
};

class HAL_ADC : public IADC {
public:
    int read(int channel) override {
        return HAL_ADC_Read(channel);
    }
};
```
Your logic code depends only on `IADC`, not on `HAL_ADC`.<br/>
In tests, you can create a mock:
```cpp
cpp

class MockADC : public IADC {
public:
    MOCK_METHOD(int, read, (int channel), (override));
};
```
Then use GoogleMock expectations directly:
```cpp
cpp

TEST(Sensor, ReadsChannelZero) {
    MockADC adc;
    EXPECT_CALL(adc, read(0)).WillOnce(Return(500));
    Sensor s(&adc);
    s.update();
}
```

# 7. Using Interfaces in Pure C
If you're restricted to C, you can emulate interfaces using `struct` + function pointers.
```c
c

typedef struct {
    int (*read)(int ch);
    void (*write)(int ch, int val);
} io_if_t;
```
Your modules receive a pointer to this `io_if_t` and never include any hardware headers.

# 8. Preprocessor Isolation for Test Builds
Sometimes you can't avoid using hardware headers.<br/>
In that case, use **conditional compilation** smartly:
```c
c

#ifdef UNIT_TEST
#include "hal_stubs.h"
#else
#include "stm32f4xx_hal.h"
#endif
```
This allows your code to build both:
- on target (real HAL),
- and on host (stubbed HAL)

⚠️ Don't fill production code with `#ifdef TESTING` everywhere -- keep it localized at boundaries

# 9. Folder Structure for Testable Firmware
Here's a clean, scalable layout
```css
firmware/
├── src/
│   ├── app/
│   │   └── motor_control.c
│   ├── drivers/
│   │   ├── motor_driver.c
│   │   └── adc_driver.c
│   ├── hal/
│   │   ├── hal_gpio.c
│   │   └── hal_adc.c
│   └── main.c
├── include/
│   ├── app/
│   ├── drivers/
│   └── hal/
└── test/
    ├── test_motor_control.cpp
    ├── mocks/
    │   ├── mock_adc.cpp
    │   └── mock_gpio.cpp
    └── CMakeLists.txt
```
- `src/spp` -> logic (testable)
- `src/drivers` -> abstractions, mocks are used here
- `src/hal` -> hardware implementations (not tested)
- `test/` -> all unit tests, mocks and fakes

# 10. Handling Global State and Singletons
Embedded projects often use globals like:
```c
c

ADC_HandleTypeDef hadc1;
```
Globals makes tests difficilt because they introduce hidden state.

Instead:
- Pass handles explicitly (`void foo(ADC_HandleTypeDef* hadc)`)
- Use static lofic state where possible
- For singleton, allow **injection or replacement** in tests.

Example:
```c
c

#ifdef UNIT_TEST
extern ADC_HandleTypeDef *g_adc;
#else
ADC_HandleTypeDef *g_adc = &hadc1;
#endif
```

# 11. Static Functions and Testability
**Static functions** are private by design -- but sometimes you want to test their logic too.

Two approaches:
1. Move logic into a small helper file that's testable directly.
2. Expose static functions only in test builds using a conditional macro:
    ```c
    c

    #ifdef UNIT_TEST 
    int static_helper(int x);
    #endif
    ```

# 12. Minimal Testable Unit Design Rules

| **Rule**| **Why** |
|---|---|
| Don't mix I/O and computation | Makes logic testable |
| Inject dependencies | Mocks and stubs become possible |
| Keep HAL at the edges | Limits hardware coupling |
| Use interfaces (C/C++) | Promotes isolation |
| Avoid globals and singletons | Prevents side-effects |
| Write small, pure functions | Easier to test and reason about |

# 13. Design Philosophy

"Write your firmware as if it had no hardware"<br/>
That mindset forces you to separate hardware specific code from the core logic -- which automatically makes your system modulate, portable, and robust