cmake_minimum_required(VERSION 3.13.1)


# Find Zephyr after setting extra modules
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(gpios)

set(BOARD_FLASH_RUNNER stm32cubeprogrammer)

target_sources(app PRIVATE 
    ../../applications/blinky_test.cpp
    ../../applications/devices/gpio/GpioDevice.cpp
)
