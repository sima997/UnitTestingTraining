#include "main_loop.hpp"
#include <sstream>

MainLoop::MainLoop(IAdc* adc, IGpio* gpio,IUart* uart,IEeprom* eeprom, Pid* pid, uint8_t heater_pin) :
        sensor_(adc), heater_(gpio, heater_pin), uart_(uart), eeprom_(eeprom), pid_(pid), setpoint_(22.0) {
            // load saved setpoint if availabel
            setpoint_ = eeprom_->load_setpoint();
        } 

void MainLoop::tick() {
    last_temp_ = sensor_.read_celsius();
    float out = pid_->calculate(setpoint_, last_temp_);
    heater_.apply_output(out);

    // Handle uart command
    std::string line = uart_->recv_line();
    if(!line.empty()) {
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;
        if (cmd == "SET") {
            float t;
            if(iss >> t) {
                setpoint_ = t;
                eeprom_->save_setpoint(setpoint_);
                uart_->send("OK\n");
            } else {
                uart_->send("ERR\n");
            }
        } else if (cmd == "GET") {
            std::ostringstream oss;
            oss << last_temp_ << "\n";
            uart_->send(oss.str());
        } else {
            uart_->send("UNKNOWN\n");
        }
    }
}


