#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/i2c_master.h"
#include "driver/gpio.h"

#include "esp_err.h"
#include "esp_log.h"

#include "ads1xxx_i2c.h"

#define ALRT_PIN        GPIO_NUM_15

// I2C Bus Handle.
i2c_master_bus_handle_t i2c_bus_handle = NULL;

// ADS Configuration Struct
ads1xxx_i2c_handle_t ads_handle = {0};

uint8_t logic_level_flag = 0; // default = 0, high = 1, low = 2.

void check_logic_level_alrt_pin_task(void * parameter) {
    for(;;) {
        if(logic_level_flag == 1) {
            ESP_LOGI(ADS1XXX_TAG, "logic level from low -> high\n");
            logic_level_flag = 0;
        } else if(logic_level_flag == 2) {
            ESP_LOGI(ADS1XXX_TAG, "logic level from high -> low\n");
            logic_level_flag = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    } 
}

void ads_oneshot_task(void * parameter) {
    for(;;) {
        // // Oneshot Single channel.
        // uint16_t adc_val = ADS_Read_Oneshot_Normal_Single_Ended(&ads_handle, CHANNEL_0_SINGLE);

        // Continuous Single Channel.
        // uint16_t adc_val = ADS_Read_ADC_Continuous_Single_Ended(&ads_handle);

        // printf("adc value: %d\n", adc_val);

        // Oneshot multi channels.
        uint16_t value[4] = {0};
        value[0] = ADS_Read_Oneshot_Normal_Single_Ended(&ads_handle, CHANNEL_0_SINGLE);
        value[1] = ADS_Read_Oneshot_Normal_Single_Ended(&ads_handle, CHANNEL_1_SINGLE);
        value[2] = ADS_Read_Oneshot_Normal_Single_Ended(&ads_handle, CHANNEL_2_SINGLE);
        value[3] = ADS_Read_Oneshot_Normal_Single_Ended(&ads_handle, CHANNEL_3_SINGLE);
        printf("channel 0: %d, channel 1: %d, channel 2: %d, channel 3: %d\n", 
                value[0], value[1], value[2], value[3]);

        vTaskDelay(pdMS_TO_TICKS(300));
    }
}

void alrt_pin_interrupt_handler(void *arg) {
    int gpio_num = (int) (uintptr_t) arg; // Safe cast for ISR argument
    if(gpio_num == ALRT_PIN) {
        if(gpio_get_level(ALRT_PIN) == 0) {
            logic_level_flag = 2;
        } else if (gpio_get_level(ALRT_PIN) == 1) {
            logic_level_flag = 1;
        }
    }
}

void app_main(void) {
    i2c_master_init(&i2c_bus_handle);

    /**************************************************ADS Module Init**************************************************/
    ADS1xx5_Basic_Init(&i2c_bus_handle, 
                        &ads_handle, 
                        ADS1115_MODULE, 
                        ADS_ADDR_GND, 
                        GAIN_DEFAULT, 
                        ADS111X_DR_128SPS);

    // // Set continuous mode, user can comment out these below lines when use Oneshot mode.
    // ADS_Set_Mode_ADC_Continuous(&ads_handle, CHANNEL_0_SINGLE);

    // // Enable comparator in Continuous mode. User can comment out these below lines if don't use Comparator.
    // ADS_Enable_Comparator_Continuous(&ads_handle,
    //                                 COMP_MODE_WINDOW,
    //                                 COMP_POL_HIGH,
    //                                 COMP_LATC_DIS,
    //                                 QUEUE_4_CONV);

    // // set threshold range.
    // ADS_Set_Threshold(&ads_handle, ADS_HIGH_THRESHOLD, 18000);
    // ADS_Set_Threshold(&ads_handle, ADS_LOW_THRESHOLD, 10000);
    /*******************************************************************************************************************/


    /*********************************************Interrupt for ALRT Pin*********************************************/ 
    // Setup EXTI for IR Receiver pin.
    gpio_reset_pin(ALRT_PIN);
    gpio_set_direction(ALRT_PIN, GPIO_MODE_INPUT); 
    gpio_set_pull_mode(ALRT_PIN, GPIO_PULLUP_ONLY); 

    // Configure interrupt trigger type
    gpio_set_intr_type(ALRT_PIN, GPIO_INTR_ANYEDGE); // Interrupt for both Rising and Falling Edge.

    // Install ISR service 
    gpio_install_isr_service(0);

    // Add callback function to GPIO pin.
    gpio_isr_handler_add(ALRT_PIN, alrt_pin_interrupt_handler, (void *) (uintptr_t) ALRT_PIN);
    /****************************************************END*********************************************************/ 

    xTaskCreate(ads_oneshot_task, "ads_oneshot_task", 4096, NULL, 5, NULL);
    xTaskCreate(check_logic_level_alrt_pin_task, "check_logic_level_alrt_pin_task", 4096, NULL, 5, NULL);
}