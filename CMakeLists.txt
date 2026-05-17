cmake_minimum_required(VERSION 3.13.1)

# Determine which project to use
if(DEFINED ENV{ZEPHYR_PROJECT})
    set(ACTIVE_PROJECT $ENV{ZEPHYR_PROJECT})
else()
    set(ACTIVE_PROJECT "gpio_gen")  # default
    message(STATUS "No ZEPHYR_PROJECT set, using default: ${ACTIVE_PROJECT}")
endif()

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(${ACTIVE_PROJECT})

set(BOARD_FLASH_RUNNER stm32cubeprogrammer)

# Include the selected project's CMakeLists
add_subdirectory(project_make/${ACTIVE_PROJECT})