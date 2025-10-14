#pragma once
#include <cstdint>
#include <string>

struct IUart {

    virtual ~IUart() = default;

    /**
     * Uart send function
     */
    virtual void send(const std::string& s) = 0;

    /**
     * Uart receive line function (blocking for simplicity)
     */
    virtual std::string recv_line() = 0;
};