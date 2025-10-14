#include "gtest/gtest.h"
#include "heater.hpp"
#include "fakes.hpp"

TEST(Heater, IsNotOn) {
    FakeGpio gpio;
    Heater heater(&gpio, 2);
    heater.apply_output(50.0);
    EXPECT_FALSE(heater.is_on());
}

TEST(Heater, IsOn) {
    FakeGpio gpio;
    Heater heater(&gpio, 2);
    heater.apply_output(50.1);
    EXPECT_TRUE(heater.is_on());
}