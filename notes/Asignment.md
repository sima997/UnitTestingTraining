
## Recommended Development Steps
### Step 1: Setup & Toolchain

- Install cmake, gcc/g++, libgtest-dev
- Create minimal CMakeLists.txt
- Verify with a “Hello, Test!” Google Test

### Step 2: Define HAL Interfaces
- Create abstract headers for ADC, GPIO, UART, EEPROM
- Ensure every module depends only on interfaces

### Step 3: Implement and Test sensor
- Write conversion logic
- Write unit tests with mock ADC

### Step 4: Implement and Test pid
- Use TDD: write failing test → implement → pass
- Test proportional, integral, derivative components

### Step 5: Implement heater_ctrl
- Control simulated GPIO  
- Unit test behavior based on PID output

### Step 6: Implement uart_iface
- Parse SET/GET commands
- Write tests with fake UART buffers

### Step 7: Implement eeprom
- Fake persistent memory
- Verify load/save operations

### Step 8: Implement main_loop
- Combine all modules
- Integration test with fake hardware

### Step 9: Add CI + Coverage
- Setup GitHub Actions
- Track coverage with LCOV or Codecov

### Step 10: Stretch Goals (Optional)
- Mutation testing with Mull
- Property-based tests
- Hardware-in-the-loop (HIL) simulation