#pragma once
#include <cstdint>

struct IAdc {
    virtual ~IAdc() = default;

    /**
     * Read raw adc value in range [0...1023]
     */
    virtual int16_t read_raw() = 0;
};