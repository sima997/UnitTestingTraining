#include "sensor.hpp"


float Sensor::read_celsius() const{
    int raw = adc_->read_raw();
    if(raw < 0) raw = 0;
    if(raw > 1023) raw = 1023;
    return (static_cast<float>(raw) / 1023.0) * 100.0;
}