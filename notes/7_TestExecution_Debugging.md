# 1. The Purpose of This Stage
Writing tests is only half of the story.<br/>
They must:
- run **consistently**
- integrate with your **build system**
- and provide **automated feedback** whenever code changes

This section covers how to:<br/>
✅ Compile & run Google Test-based tests on host<br/>
✅ Integrate with CMake or Makefiles<br/>
✅ Debug test failures like normal code<br/>
✅ Generate coverage reports<br/>
✅ Run tests automatically via CI pipelines<br/>
✅ Optionally run tests on target hardware (embedded CI)<br/>

# 2. Host-Based Execution - The Nomal Case
## Why test on host?
Because:
- it's **fast** (hundreds of tests per second)
- it doesn't require flashing hardware
- it supports ful C++ standard libraries and GTest tooling

## Typical Workflow
1. **Write tests** under `test/`
2. **Build** with CMake or Makefile
3. **Run** executable on your PC
4. **View** color-coded output in the terminal or HTML report

## Example: Minimal CMake Configuration
```cmake
cmake

cmake_minimum_required(VERSION 3.20)
project(embedded tests LANGUAGUES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE Debug)

# Add production source code
add_library(firmware STATIC
        src/sensor.c
        src/motor.c
)
target_include_directories(firmware PUBLIC include)

# Add test executables
add_executable(unit_tests
        test/test_sensor.cpp
        test/test_motor.cpp
)

#Link against GTest
find_package(GTest REQUIRED)
target_link_libraries(unit_tests
        firmware
        GTest::gtest_main
)

enable_testing()
add_test(NAME ALlTests COMMAND unit_tests)
```

Then build and run:
```bash
bash

mkdir build && cd build
cmake ..
make
ctest --output-on-failure
```

## Example Output
```css
[==========] Running 12 tests from 3 test cases.
[----------] Global test environment set-up.
[ RUN      ] PIDController.OutputWithinLimits
[       OK ] PIDController.OutputWithinLimits (0 ms)
[----------] Global test environment tear-down
[==========] 12 tests from 3 test cases ran. (1 ms total)
[  PASSED  ] 12 tests.
```
✅ Fast feedback<br/>
✅ Auto summary<br/>
✅ Works in any CI system<br/>

# 3. Debugging Failing Tests
When a test fails:
```yaml
[  FAILED  ] SensorFilter.NoiseSuppression (sensor_filter.cpp:42)
Expected equality of these values:
  output
    Which is: 0.34
  expected
    Which is: 0.40
```
## Tips for Effective Debugging
- **Use breakpoints**: Tests are normal executables -- open them in your IDE and debug line by line
- **Print intermediate values**: `std::cout << "ADC="<< adc << "\n";`
- **Use `ASSERT_*` to stop early:** Prevents cascading filures.
- **Run a single test:**
```bash
bash

./unit_tests --gtest_filter=SensorFilter.NoiseSuppression
```
- **List all tests:**
```bash
bash

./unit_tests --gtest_list_tests
```

# 4. Test Output Customization
Google Test provides rich control via command-line flags:
| **Flag** | **Description** | **Example** |
|---|---|---|
| `--gtest_filter` | Run subset of tests | `--gtest_filter=PID*` |
| `--gtest_repeat` | Repeat N times | `--gtest_repeat=1000` |
| `--gtest_break_on_failure` | Stop on first fail | Useful in debug runs |
| `--gtest_shuffle` | Randomize order | Detect interdependent tests |
| `--gtest_output=xml:report.xml` | Generate machine-readable report | Used by CI dashboards |

# 5. Code Coverage Analysis
**Code coverage** measures which parts of your firmware code were executed durring tests.

## Steps (GCC + gcov + lcov)
```bash
bash

cmake -DCMAKE_C_FLAGS="--coverage" -DCMAKE_CXX_FLAGS="--coverage" ..
make
./unit_tests
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory out
```

Open `out/index.html` to view annotated coverage

## Example Coverage Metrics
| **Metric** | **Meaning** | **Target** |
|---|---|---|
| **Line Coverage** | % of lines executed | 80-90% |
| **Function Coverage** | % of functions executed | 90% |
| **Branch Coverage** | % of conditional paths covered | 70% |

Avoid obsessing over 100% -- instead, ensure **critical logic paths** are tested.

# 6. Inegrating Unit Tests into Build Pipelines
## Continous Integration Overview
Every time code changes:
1. Build firmware (host + target if needed)
2. Run all tests
3. Generate coverage
4. Publish report/block merge if tests fail

## Example GitHub Actions Workflow
```yaml
yaml

name: Firmware Unit Tests
on: [push, pull_request]

jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install deps
        run: sudo apt-get install cmake g++ libgtest-dev lcov
      - name: Build
        run: cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build
      - name: Run tests
        run: cd build && ctest --output-on-failure
      - name: Generate coverage
        run: |
          cd build
          lcov --capture --directory . --output-file coverage.info
          genhtml coverage.info --output-directory coverage
      - name: Upload results
        uses: actions/upload-artifact@v4
        with:
          name: coverage-report
          path: build/coverage/
```
✅ Runs tests on every commit<br/>
✅ Fails PRs automatically if tests fail<br/>
✅ Provides coverage report in CI artifacts<br/>

# 7. Running Tests on Target (Optional)
Most unit tests run on the **host**, but occasionally you need to validate on tge **target MCU**:
- Timing-sensitive algorithms
- Integration with real peripherals
- Testing HAL wrappers

## Approaches
| **Method** | **Description** | **Pros** | **Cons** |
|---|---|---|---|
| **Serial Test Harness** | MCU runs tests, sends results over UART | Real hardware, simple | Manual setup, slower |
| **Debug Probe (GDB)** | Run tests via debugger on target | Realistic | Complex automation |
| **Embedded Test Runner** | Lightweight framework on MCU | Works standalone | Requires custom harness |

For example, frameworks like **Unity** or **Ceedling** can run "on-target" unit tests with minimal resources.<br/>
⚠️ Google Test is not well-suited for bare-metal execution (needs malloc, iostream, etc.).
For on-target testing, prefer lighter frameworks and reserve GTest for host logic.

# 8. Automating Host vs. Target Builds
Use CMake options or Makefile flags:
```cmake
cmake

option(UNIT_TEST "Enable unit testing" OFF)

if(UNIT_TEST)
    add_executable(unit_tests ...)
else()
    add_executable(firmware.elf ...)
endif()
```

Then build with:
```bash
bash

cmake -DUNIT_TEST=ON ..
```

Your CI can run both configurations separately

# 9. Debugging Test Failures in CI
When a CI test fails:
- Examine **logs** for `FAILED` tests
- Reproduce locally using `--gtest_filter`
- If coverage drops unexpectedly, inspect report to find untested lines
- For flaky tests:
  - Use `--gtest_repeat=50 --gtest_shuffle` to stress-test determinism

# 10. Hardware-in-the-Loop (HIL) Integration
For complex embedded systems:
- Use your PC-hosted unit tests for **algorithmic correctness**
- Add **integration tests** on target to verify:
  - Peripheral behavior
  - Communication stacks
  - Power management

Modern CI systems (like GitLab or Jenkins) can trigger physical devices in test labs using relay switches or remote flashing.

Architecture:
```
Developer Push → CI → Build → Deploy to Board → Run Integration Tests → Report
```

# 11. Best Practice for Execution & Automation
| **Principle** | **Why** |
|---|---|
| Keep unit tests | Faster, easier automation |
| Separate logic from HAL | Makes host testing possible |
| Automate via CI | Guarantees consistency |
| Collect coverage | Identify untested logic |
| Test early, test often | Prevents regression buildup |
| Keep tests short | CI-friendly (<1 min total) |
| Use clear logs | Simplify debugging |

# 12. Example End-to-End Workflow
```sql
$ git push
     ↓
GitHub Actions:
    1. Build firmware (host)
    2. Run GTest suite
    3. Generate coverage
    4. Upload HTML report
     ↓
Result:
✅ Tests pass → Merge allowed
❌ Tests fail → PR blocked, developer notified
```
You get a fully automated safety net for every commit.

# 13. Advanced Tooling
| **Tool** | **Purpose** |
|---|---|
| **CTest** | Runs GTest inside CMake |
| **LCOV + genhtml** | Coverage visualization |
| **gcovr** | Simple XML/HTML coverage reports |
| **cppcheck / clang-tidy** | Static analysis (can run alongside tests) |
| **SonarQube** | Continous quality monitoring |
| **Docker** | Containerize test envinronments for reproducibility |


