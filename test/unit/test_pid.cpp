#include "gtest/gtest.h"
#include "fakes.hpp"
#include "pid.hpp"
/**
 * TDD approach
 */

/**
 * Test 1 - check pid object and its method
 */
TEST(Pid, ZeroErrorProducesZeroOutput) {
    Pid pid(1.0, 0.0, 0.0);
    float out = pid.calculate(0.0, 0.0);
    EXPECT_FLOAT_EQ(out, 0.0f);
}

/**
 * Test 2 - check proportional term
 */
TEST(Pid, ProportionalTermScalesWithError) {
    Pid pid(1.0, 0.0, 0.0);
    EXPECT_FLOAT_EQ(pid.calculate(10.0, 5.0), 5.0);
}

TEST(Pid, OutputMaxLimit) {
    Pid pid(200.0, 0.0, 0.0,0.0, 100.0);
    EXPECT_FLOAT_EQ(pid.calculate(10.0,1.0),100.0);
}

TEST(Pid, OutputMinLimit) {
    Pid pid(200.0, 0.0, 0.0,0.0, 100.0);
    EXPECT_FLOAT_EQ(pid.calculate(10.0,11.0),0.0);
}

TEST(Pid, IntegratorIsGrowing) {
    Pid pid(0.0, 1.0, 0.0);
    float out1 = pid.calculate(10.0, 5.0);
    float out2 = pid.calculate(10.0, 5.0);
    EXPECT_GT(out2, out1);
}

TEST(Pid, IntegratorIsDecreasing) {
    Pid pid(0.0, 1.0, 0.0, -100.0, 100.0);
    float out1 = pid.calculate(10.0, 15.0);
    float out2 = pid.calculate(10.0, 15.0);
    EXPECT_LT(out2, out1);
}



