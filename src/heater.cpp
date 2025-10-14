#include "heater.hpp"

Heater::Heater(IGpio* gpio, uint8_t pin) : gpio_(gpio) , pin_(pin) {}

void Heater::apply_output(float pid_output) {
    gpio_->write_pin(pin_, pid_output > 50.0);
}

bool Heater::is_on() {
    return state_;
}