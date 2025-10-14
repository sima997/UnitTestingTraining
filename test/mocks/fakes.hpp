#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include "IAdc.hpp"
#include "IGpio.hpp"
#include "IUart.hpp"
#include "IEeprom.hpp"



// simple fake ADC
struct FakeAdc : public IAdc {
    int16_t value = 512;
    int16_t read_raw() override { return value; }
};

// simple GPIO fake
struct FakeGpio : public IGpio {
    std::unordered_map<int,bool> states;
    
    bool read_pin(uint16_t pin) override {
        return states[pin];
    }

    void write_pin(uint16_t pin, bool state) override {
        states[pin] = state;
    }
};

struct FakeUart : public IUart {
    std::string input_line;
    std::string last_sent;

    void send(const std::string& s) override { last_sent = s; }

    std::string recv_line() override {
        std::string t = input_line;
        input_line.clear(); // Consume
        return t;
    }
};

struct FakeEeprom : public IEeprom {
    float value = 22.5;

    void save_setpoint(float temp_c) override { value = temp_c; }
    
    float load_setpoint() override { return value; }

};