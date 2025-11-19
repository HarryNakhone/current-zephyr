cmake_minimum_required(VERSION 3.13.1)


find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(nrf_wireless)

set(BOARD_FLASH_RUNNER stm32cubeprogrammer)

target_sources(app PRIVATE applications/stm_rf_tr.c)