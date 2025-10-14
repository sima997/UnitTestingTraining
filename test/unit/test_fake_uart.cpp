#include "gtest/gtest.h"
#include "fakes.hpp"
#include <string>

TEST(FakeUart, Send) {
    FakeUart uart;
    std::string msg = "Hello\n";
    uart.send(msg);
    EXPECT_EQ(msg, uart.last_sent);
}

TEST(FakeUart, Receive) {
    FakeUart uart;
    std::string msg = "Input\n";
    uart.input_line = msg;
    std::string recv = uart.recv_line();
    EXPECT_EQ(recv, msg);
    EXPECT_TRUE(uart.input_line.empty());
}