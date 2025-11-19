#ifndef FLYING_FISH_SERVICE_H
#define FLYING_FISH_SERVICE_H

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

int flying_fish_init(void);

int flying_fish_read(void);

#endif // FLYING_FISH_SERVICE_H