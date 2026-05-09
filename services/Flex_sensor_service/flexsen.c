#include "flexsen.h"

#if !DT_NODE_EXISTS(DT_PATH(zephyr_user)) || \
	!DT_NODE_HAS_PROP(DT_PATH(zephyr_user), io_channels)
#error "No suitable devicetree overlay specified"
#endif

#define DT_SPEC_AND_COMMA(node_id, prop, idx) \
	ADC_DT_SPEC_GET_BY_IDX(node_id, idx),

/* Data of ADC io-channels specified in devicetree. */
static const struct adc_dt_spec adc_channels[] = {
	DT_FOREACH_PROP_ELEM(DT_PATH(zephyr_user), io_channels,
			     DT_SPEC_AND_COMMA)
};

Data_sen data_sen;

struct k_mutex sensor_mutex;

int flex_init(void)
{
   int err;

   k_mutex_init(&sensor_mutex);
   

   for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++){
    if (!adc_is_ready_dt(&adc_channels[i])){
        printk("");
        return 0 ;
    }

    err = adc_channel_setup_dt(&adc_channels[i]);
    if (err < 0){
        printk("Could not setup channel num %d  (%d)\n", i, err);
        return 0;
    }
   }

   return 1;

}


void flex_read_all(void)
{
    int err;
    uint32_t count =0;
    uint16_t buf;

    struct adc_sequence sequence = {
        .buffer = &buf,

        .buffer_size = sizeof(buf),
    };

    
    #ifndef CONFIG_COVERAGE
        while (1){

    #else   
        for (int k= 0; k < 10; k++){
    #endif

            printk("ADC reading [%u]:\n", count++);
            k_mutex_lock(&sensor_mutex, K_FOREVER);
            
            for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++){
                int32_t val_mv;

                // printk("- %s, channel %d: ", adc_channels[i].dev->name, adc_channels[i].channel_id); UNCOMMENT THIS

                (void)adc_sequence_init_dt(&adc_channels[i],&sequence);

                err = adc_read_dt(&adc_channels[i], &sequence);

                if (err < 0){
                    printk("Couldnt read %d \n", err );
                    continue;
                }

                if (adc_channels[i].channel_cfg.differential){
                    val_mv = (int32_t)((int16_t)buf);
                } else{
                    val_mv = (int32_t)buf;
                }

                printk("%"PRId32, val_mv);
                err = adc_raw_to_millivolts_dt(&adc_channels[i], &val_mv);

                if (err < 0) {
				    printk(" (value in mV not available)\n");
			    } else {
                    data_sen.values[i] = val_mv;
				   /// printk(" = %"PRId32" mV\n", val_mv);  UNCOMMENT THIS
                    
			    }
            }

            k_mutex_unlock(&sensor_mutex);

            k_sleep(K_MSEC(15));
        }
  
}