cmake_minimum_required(VERSION 3.13.1)


# Find Zephyr after setting extra modules
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(adcs)

set(BOARD_FLASH_RUNNER stm32cubeprogrammer)

target_sources(app PRIVATE 
    ../../applications/soundsen_adc_test.cpp
    ../../applications/devices/gpio/GpioDevice.cpp
    ../../applications/devices/adc/AdcDevice.cpp
)
