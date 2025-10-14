cmake_minimum_required(VERSION 3.16)
project(SmartThermostat LANGUAGES CXX)

# Use modern C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Add include directory for all targets
include_directories(${PROJECT_SOURCE_DIR}/include)

# Add source and test directories
add_subdirectory(src)
add_subdirectory(test)
