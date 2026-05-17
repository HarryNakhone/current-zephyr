#ifndef GPIODEVICE_H
#define GPIODEVICE_H

#include "../Device.hpp"


class GpioDevice : public Device <gpio_dt_spec> {

    private:
        const struct device * port;
        uint8_t pin;
        gpio_dt_flags_t flag;


    public: 
        GpioDevice(const gpio_dt_spec& spec);
        const struct device *getDevice() const override;
        int configure(gpio_flags_t flags) const;
        int toggle() const;
        uint8_t getPin() const;
        

};

#endif