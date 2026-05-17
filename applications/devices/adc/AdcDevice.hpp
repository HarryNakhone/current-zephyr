#ifndef ADCDEVICE_H
#define ADCDEVICE_HP

#include "../Device.hpp"

class AdcDevice : public Device<adc_dt_spec> {
    private:
        const struct device * adc_dev;
        uint8_t channel_id;
        struct adc_channel_cfg channel_cfg;
        uint16_t vref_mv;
        uint8_t resolution;

        int16_t buf_;
        struct adc_sequence sequence_{};
    public:

    AdcDevice(const adc_dt_spec& spec);

    const struct device * getDevice() const override;

    uint8_t getChannelId() const;
    struct adc_channel_cfg getChannelCfg() const;
    uint16_t getVref() const;
    uint8_t getResolution() const;

    int adcSetup() const;
    int readSample();

    int16_t getBuffer() const;

    int adcSequenceInit();
    struct adc_sequence * getSequence();


        
};

#endif