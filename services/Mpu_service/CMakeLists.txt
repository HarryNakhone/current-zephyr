zephyr_library_named(MP)
zephyr_library_sources(mpu92.c)
target_include_directories(MP PUBLIC ${CMAKE_CURRENT_LIST_DIR})