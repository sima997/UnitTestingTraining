#pragma once

class Pid {
public:
    /**
     * Constructor
     */
    Pid(float kp = 1.0, float ki = 0.0, float kd = 0.0, float out_min = 0.0, float out_max = 100.0);

    /**
     * Calculate Pid output
     */
    float calculate(float setpoint, float error);

    /**
     * Reset PID
     */
    void reset();

    /**
     * Set gains
     */
    void set_gains(float kp, float ki, float kd);

private:
    float kp_, ki_, kd_;
    float out_min_, out_max_;
    float integral_;
    float prev_error_;
};