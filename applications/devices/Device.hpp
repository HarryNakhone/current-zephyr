#ifndef DEVICE_H
#define DEVICE_H

#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/sys/printk.h>
template<typename TSpec>  // Generic DT_SPEC

class Device{

    protected:

        const TSpec& dtspec;  // & operator means reference, not copying.
    
    public:
        Device(const TSpec& spec) : dtspec(spec){}

        const TSpec * getSpec() const{
            return &dtspec;
        }


        // ************* Generic function for all device  ****** //
        virtual const struct device * getDevice() const = 0;  //pure virtual because each device has their own data field name, port for gpio, bus for spi/i2c etc...


        virtual const char * getName() const {
            return getDevice()->name;
        };
        
        virtual const void * getConfig() const {
            return getDevice()->config;
        };

        virtual const void * getApi() const {
            return getDevice()->api;
        };

        virtual bool isReady() const {
            return device_is_ready(getDevice());
        }

        virtual ~Device() = default;

        void deviceName() const {
            printk("Device name: %s ", getName());
        }




    
};


#endif