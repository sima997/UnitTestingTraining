#pragma once
#include "IAdc.hpp"

class Sensor{
public:
    explicit Sensor(IAdc* adc) : adc_(adc) {};

    float read_celsius() const;

private:
    IAdc* adc_;
};