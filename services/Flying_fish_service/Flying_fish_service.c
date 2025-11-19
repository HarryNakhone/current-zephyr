#include "Flying_fish_service.h"


#define IR_NODE DT_ALIAS(irsensor)

#if !DT_NODE_HAS_STATUS(IR_NODE, okay)
#error "IR sensor node alias 'irsensor' is not defined in the device tree"
#endif

static const struct gpio_dt_spec ir_sensor = GPIO_DT_SPEC_GET(IR_NODE, gpios);

int flying_fish_init(void)
{
    
    if (!device_is_ready(ir_sensor.port)) {
        return -ENODEV;
    }

    return gpio_pin_configure_dt(&ir_sensor, GPIO_INPUT);
}

int flying_fish_read(void)
{
    return gpio_pin_get_dt(&ir_sensor);
}
