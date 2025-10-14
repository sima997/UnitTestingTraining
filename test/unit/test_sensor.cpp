#include "gtest/gtest.h"
#include "fakes.hpp"
#include "sensor.hpp"

TEST(Sensor, ConvertsMidpoint) {
    FakeAdc adc;
    adc.value = 512;
    Sensor s(&adc);
    float temp = s.read_celsius();
    EXPECT_NEAR(temp,50.0, 0.5);
}

TEST(Sensor, ClampsBelowZero) {
    FakeAdc adc;
    adc.value = -200;
    Sensor s(&adc);
    EXPECT_NEAR(s.read_celsius(), 0.0, 0.01);
}

TEST(Sensor, ClampsAboveMax) {
    FakeAdc adc;
    adc.value = 2000;
    Sensor s(&adc);
    EXPECT_NEAR(s.read_celsius(), 100.0, 0.01);
}
