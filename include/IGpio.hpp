#pragma once
#include <cstdint>

struct IGpio {
    virtual ~IGpio() = default;

    /**
     * Read pin function
     */
    virtual bool read_pin(uint16_t pin) = 0;

    /**
     * Write pin function
     */
    virtual void write_pin(uint16_t pin, bool state) = 0;
};