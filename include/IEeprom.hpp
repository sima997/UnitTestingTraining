#pragma once

struct IEeprom {
    virtual ~IEeprom() = default;

    /**
     * Save setpoint to EEPROM
     */
    virtual void save_setpoint(float temp_c) = 0;
    
    /**
     * Load setpoint from EEPROM
     */
    virtual float load_setpoint() = 0;
};