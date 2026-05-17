#include "AdcDevice.hpp"


AdcDevice::AdcDevice(const adc_dt_spec& spec): Device<adc_dt_spec>(spec){
    adc_dev = spec.dev;
    channel_id = spec.channel_id;
    channel_cfg = spec.channel_cfg;
    vref_mv = spec.vref_mv;
    resolution = spec.resolution;   

    /// adc_sequence struct
    memset(&sequence_, 0, sizeof(sequence_)); // initialize all fields to be 0;

    sequence_.channels = BIT(channel_id);;
    sequence_.buffer = &buf_;
    sequence_.buffer_size = sizeof(buf_);
    sequence_.resolution = resolution;




}

const struct device *AdcDevice::getDevice() const{
    return adc_dev;
}

uint8_t AdcDevice::getChannelId() const {
    return channel_id;
}

struct adc_channel_cfg AdcDevice::getChannelCfg() const {
    return channel_cfg;
}

uint16_t AdcDevice::getVref() const {
    return vref_mv;
}

uint8_t AdcDevice::getResolution() const {
    return resolution;
}

int AdcDevice::adcSetup() const {
    int err;
    err = adc_channel_setup_dt(&dtspec);
     if (err < 0){
        printk("Cannot setup adc channel");
        return 0;
    }
    return err;
}

int AdcDevice::readSample() {
    int err;
    err = adc_read_dt(&dtspec, getSequence());
    return  err; // getDevice() return pointer to device, getSequence() return address of adc_sequence pointer.
}

int16_t AdcDevice::getBuffer() const {
    return buf_;
}

int AdcDevice::adcSequenceInit() {
    int err;
    err = adc_sequence_init_dt(&dtspec, getSequence());

    if (err < 0) {
		 printk("Could not initalize sequence");
		return 0;
	}

    return err;
}
struct adc_sequence * AdcDevice::getSequence() {          
    return &sequence_;
}
