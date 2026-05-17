#include "GpioDevice.hpp"

GpioDevice::GpioDevice(const gpio_dt_spec& spec) : Device<gpio_dt_spec>(spec){};

const struct device * GpioDevice::getDevice() const{

    return dtspec.port;  // dtspec is a data field from Device base class, this return a device struct called "port"
}

int GpioDevice::configure(gpio_flags_t flags) const {
    return gpio_pin_configure_dt(&dtspec, flags); // set OUTPUT ACTIVE or INPUT
}

int GpioDevice::toggle() const{
    return gpio_pin_toggle_dt(&dtspec); // toggle
}

uint8_t GpioDevice::getPin() const {
    return dtspec.pin; // dtspec is a data field from Device base class
}

