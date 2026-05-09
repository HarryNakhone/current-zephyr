cmake_minimum_required(VERSION 3.13.1)


list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/services/Pca_service)

# Find Zephyr after setting extra modules
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(flex_arm)

set(BOARD_FLASH_RUNNER stm32cubeprogrammer)

# Include local headers
target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/services/Pca_service)


target_sources(app PRIVATE applications/nrf_dog_two.c)
