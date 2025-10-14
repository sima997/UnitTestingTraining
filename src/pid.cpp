#include "pid.hpp"


 Pid::Pid(float kp, float ki, float kd, float out_min, float out_max) : 
    kp_(kp), ki_(ki), kd_(kd), out_min_(out_min), out_max_(out_max) {}

float Pid::calculate(float setpoint, float measurement) {
    float error = setpoint - measurement;
    integral_ += error;
    float derivative = error - prev_error_;
    prev_error_ = error;
    float out = kp_ * error + ki_ * integral_ + kd_ * derivative;
    if(out > out_max_) out = out_max_;
    else if(out < out_min_) out = out_min_;
    return out;
}

void Pid::reset() {
    integral_ = 0;
    prev_error_ = 0;
}

void Pid::set_gains(float kp, float ki, float kd) {
    kp_ = kp;
    ki_ = ki;
    kd_ = kd;
}