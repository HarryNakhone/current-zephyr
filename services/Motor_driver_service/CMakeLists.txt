zephyr_library_named(MOD)
zephyr_library_sources(motor_driver.c)
target_include_directories(MOD PUBLIC ${CMAKE_CURRENT_LIST_DIR})