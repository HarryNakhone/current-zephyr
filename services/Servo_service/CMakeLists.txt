zephyr_library_named(SVS)
zephyr_library_sources(servo_service.c)
target_include_directories(SVS PUBLIC ${CMAKE_CURRENT_LIST_DIR})