#pragma once
#include <string>
#include "IAdc.hpp"
#include "IGpio.hpp"
#include "IUart.hpp"
#include "IEeprom.hpp"
#include "sensor.hpp"
#include "pid.hpp"
#include "heater.hpp"

class MainLoop {
public:
    MainLoop(IAdc* adc, IGpio* gpio,IUart* uart,IEeprom* eeprom, Pid* pid, uint8_t heater_pin);

    // single tick: read, compute, apply, handle uart once
    void tick();

    double last_temperature() const { return last_temp_; }

private:
    Sensor sensor_;
    Heater heater_;
    Pid* pid_;
    IAdc* adc_;
    IGpio* gpio_;
    IUart* uart_;
    IEeprom* eeprom_;
    float setpoint_;
    float last_temp_;

};