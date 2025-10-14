#pragma once
#include "IGpio.hpp"
#include <cstdint>

class Heater {
public:
    Heater(IGpio* gpio, uint8_t pin);

    void apply_output(float pid_output);

    bool is_on();

private:
    IGpio* gpio_;
    uint8_t pin_;
    bool state_;
};