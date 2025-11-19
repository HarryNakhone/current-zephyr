zephyr_library_named(HCS)
zephyr_library_sources(HCSR04_service.c hc_threads.c)
target_include_directories(HCS PUBLIC ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/../L298n_service)