zephyr_library_named(NRF)
zephyr_library_sources(nrf24.c)
target_include_directories(NRF PUBLIC ${CMAKE_CURRENT_LIST_DIR})