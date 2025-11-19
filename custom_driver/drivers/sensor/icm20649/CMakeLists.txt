# SPDX-License-Identifier: Apache-2.0

zephyr_library()

zephyr_library_sources(icm20649.c)
zephyr_library_sources_ifdef(CONFIG_MPU9250_TRIGGER mpu9250_trigger.c)

