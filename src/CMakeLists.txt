# Create a library from all source files
file(GLOB SRC_FILES *.cpp)

add_library(thermostat_lib ${SRC_FILES})

target_include_directories(thermostat_lib PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
