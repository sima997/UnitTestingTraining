#include "gtest/gtest.h"
#include "fakes.hpp"

TEST(Eeprom, StoreSetpoint) {
    FakeEeprom eeprom;
    float value = 25.8f;
    eeprom.save_setpoint(value);
    EXPECT_FLOAT_EQ(eeprom.value, value);
}

TEST(Eeprom, LoadSetpoint) {
    FakeEeprom eeprom;
    float value = eeprom.load_setpoint();
    EXPECT_FLOAT_EQ(eeprom.value, value);
}