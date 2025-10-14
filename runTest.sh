mkdir -p build
cmake -G "MinGW Makefiles" -B build -DUNIT_TEST=ON
cmake --build build
ctest --test-dir D:/SoftwareDev/UnitTestingTraining/build/test --output-on-failure

