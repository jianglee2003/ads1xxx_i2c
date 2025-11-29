/**
 * ADS1115_I2C.h
 *
 *  Created on: Nov 22, 2025
 *      Author: Jianglee
 *  IMPORTANT:
 *  - this library can be used for both ADS1015 or ADS1115 ADC Module.
 *
 *  INFO:
 * 		Chip		Bit shift		Shift direction		Resolution
 *		ADS1015		4				Right				12-bit (internal 16-bit with 4 LSB unused)
 *		ADS1115		0				None				Full 16-bit resolution
 * 
 * NOTE:
 * User manual: 
 * 1) Initialization
 * 		i2c_master_init() 		- Init I2C master bus.
 * 		ADS1xx5_Basic_Init() 	- basic init, this will store all the basic parameters into ADS Configuration Struct.
 * 		ADS_Set_Gain() 			- set gain factor (Optional).
 * 		ADS_Set_Datarate() 		- set datarate (Optional).
 * 		ADS_Set_Threshold() 	- set threshold (Optional).
 *
 * 2) Using in Oneshot mode
 * 		ADS_Read_Oneshot_Normal_Single_Ended() 		- read ADC in single channel.
 * 		ADS_Read_Oneshot_Normal_Differential() 		- read ADC in differential channel.
 * 		ADS_Read_Oneshot_Comparator_Single_Ended() 	- read single channel with Comparator.
 * 		ADS_Read_Oneshot_Comparator_Differential() 	- read differential channel with Comparator.
 * 
 * 3) Using in Continuous mode
 * 		ADS_Set_Mode_ADC_Continuous() 			- Enable Continuous mode (Only call once).
 * 		ADS_Enable_Comparator_Continuous() 		- Enable Comparator in Continuous mode (Only call once - Optional).
 * 		ADS_Disable_Comparator_Continuous() 	- Disable Comparator.
 * 		ADS_Read_ADC_Continuous_Single_Ended() 	- read Continuous Single Channel ADC value.
 * 		ADS_Read_ADC_Continuous_Differential() 	- read Continuous Differential Channel ADC value.
 */

#include "ads1xxx_i2c.h"

/**
 * @brief Initialize I2C master Bus.
 * @note this function was declared with attribute "weak", that means user can modify to their own Bus Init function.
 */
void i2c_master_init(i2c_master_bus_handle_t *bus_handle) {
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, bus_handle));
}

/**
 * @brief Check all the devices which are connected to the I2C bus.
 * @note this function was declared with attribute "weak", that means user can modify to their own Bus Init function.
 */
void i2c_addr_check(i2c_master_bus_handle_t *bus_handle) {
    for (uint8_t addr = 1; addr < 127; addr++) {
        esp_err_t ret = i2c_master_probe(*bus_handle, addr, 1000 / portTICK_PERIOD_MS);
        if (ret == ESP_OK) {
            printf("Found device at 0x%02X\n", addr);
        }
    }
}


// ---------------------------------------------LOW-LEVEL-FUNCTIONS------------------------------------------------------
static esp_err_t ADS_writeRegister(i2c_master_dev_handle_t dev_handle, uint8_t reg, uint16_t value) {
    uint8_t data[3];
    data[0] = reg;             // register pointer
    data[1] = value >> 8;      // MSB
    data[2] = value & 0xFF;    // LSB

    return i2c_master_transmit(dev_handle, data, sizeof(data), pdMS_TO_TICKS(1000));
}

static esp_err_t ADS_readRegister(i2c_master_dev_handle_t dev_handle, uint8_t reg, uint16_t *value) {
    uint8_t data[2];

    // Step 1: Send register pointer
    esp_err_t ret = i2c_master_transmit(dev_handle, &reg, 1, pdMS_TO_TICKS(1000));
    if (ret != ESP_OK) {
        return ret;
    }

    // Step 2: Receive 2 bytes
    ret = i2c_master_receive(dev_handle, data, sizeof(data), pdMS_TO_TICKS(1000));
    if (ret != ESP_OK) {
        return ret;
    }

    *value = ((uint16_t)data[0] << 8) | data[1]; // convert to uint16_t

    return ESP_OK;
}
// ----------------------------------------------------------------------------------------------------------------------

// Basic Init for ADS Module.
esp_err_t ADS1xx5_Basic_Init(i2c_master_bus_handle_t *bus_handle,
                            ads1xxx_i2c_handle_t *ads_i2c_handle,
                            module_type_t module,
                            ads_i2c_addr_t i2cAddress,
                            adsGain_t gain,
                            ads_datarate_t datarate) {
	// ads_i2c_handle->m_i2cAddress = i2cAddress << 1; // ADS device address on I2C bus (shifted left by 1 for HAL)
    ads_i2c_handle->m_i2cAddress = i2cAddress;

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = i2cAddress,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ
    };
    esp_err_t err = i2c_master_bus_add_device(*bus_handle, &dev_cfg, &ads_i2c_handle->ads_device_handle);
    if(err != ESP_OK) {
        ESP_LOGE(ADS1XXX_TAG, "fail to add ADS device to I2C Bus: %s", esp_err_to_name(err));
    }

	// Setup converstion delay for each type of module.
	if (module == ADS1115_MODULE) {
		ads_i2c_handle->m_bitShift = 0;
	} else if (module == ADS1015_MODULE) {
		ads_i2c_handle->m_bitShift = 4;
	}

	// Setup bit shift of result for each type of module.
	if (module == ADS1115_MODULE) {
		ads_i2c_handle->m_conversionDelay = ADS111X_CONVERSIONDELAY;
	} else if (module == ADS1015_MODULE) {
		ads_i2c_handle->m_conversionDelay = ADS101X_CONVERSIONDELAY;
	}

	ads_i2c_handle->m_gain = gain; /* Set gain range */
	ads_i2c_handle->m_datarate = datarate; /* Set datarate */

    esp_err_t ret = i2c_master_probe(*bus_handle, i2cAddress, pdMS_TO_TICKS(1000));
    if(ret != ESP_OK) {
        ESP_LOGE(ADS1XXX_TAG, "fail to connect to ADS Module: Addr: %02X, error: %s", i2cAddress, esp_err_to_name(ret));
    }
    return ret;
}



// Set gain factor for ADS module.
void ADS_Set_Gain(ads1xxx_i2c_handle_t *ads_i2c_handle, adsGain_t gain) {
    ads_i2c_handle->m_gain = gain;
}

// Get current gain factor of ADS module.
adsGain_t ADS_Get_Gain(ads1xxx_i2c_handle_t *ads_i2c_handle) {
    return ads_i2c_handle->m_gain;
}



// Set datarate for ADS module.
void ADS_Set_Datarate(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_datarate_t datarate) {
	ads_i2c_handle->m_datarate = datarate;
}

// get current datarate of ADS module.
ads_datarate_t ADS_Get_Datarate(ads1xxx_i2c_handle_t *ads_i2c_handle) {
	return ads_i2c_handle->m_datarate;
}



// Set threshold values for ADS1xxx
void ADS_Set_Threshold(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_threshold_type_t thres_type, int16_t thres_val) {
    uint16_t shifted = (uint16_t)(thres_val << ads_i2c_handle->m_bitShift);

    if (thres_type == ADS_HIGH_THRESHOLD) {
        ADS_writeRegister(ads_i2c_handle->ads_device_handle,
                          ADS1XXX_REG_POINTER_HITHRESH,
                          shifted);
    }
    else if (thres_type == ADS_LOW_THRESHOLD) {
        ADS_writeRegister(ads_i2c_handle->ads_device_handle,
                          ADS1XXX_REG_POINTER_LOWTHRESH,
                          shifted);
    }
}

// Get current threshod value.
int16_t ADS_Get_Threshold(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_threshold_type_t thres_type) {
    uint16_t raw = 0;
    esp_err_t ret;

    if (thres_type == ADS_HIGH_THRESHOLD) {
        ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_HITHRESH, &raw);
    }
    else if (thres_type == ADS_LOW_THRESHOLD) {
        ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_LOWTHRESH, &raw);
    }
    else {
        return 0;   // or -1 depending on your needs
    }

    if (ret != ESP_OK) {
        return 0;   // return safe fallback
    }

    return (int16_t)(raw >> ads_i2c_handle->m_bitShift);
}



// Read Oneshot conversion for Single-Ended channel.
uint16_t ADS_Read_Oneshot_Normal_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle, 
                                              ads_channel_t single_channel) {
    // Start with default config values
    uint16_t config = 0;
    config =
        ADS1XXX_REG_CONFIG_CQUE_NONE   |  // Disable comparator
        ADS1XXX_REG_CONFIG_CLAT_NONLAT |  // Non-latching
        ADS1XXX_REG_CONFIG_CPOL_ACTVLOW|  // Alert/Rdy active low
        ADS1XXX_REG_CONFIG_CMODE_TRAD;    // Traditional comparator

    // Set PGA/voltage range
    config |= ads_i2c_handle->m_gain;

    // Set data rate
    config |= ads_i2c_handle->m_datarate;

    // Set Oneshot mode
    config |= ADS1XXX_REG_CONFIG_MODE_SINGLE;

    // Set single channel
    config |= single_channel;

    // Set 'start single-conversion' bit
    config |= ADS1XXX_REG_CONFIG_OS_SINGLE;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Wait for conversion (depends on data rate, e.g., 8-128 SPS)
    vTaskDelay(pdMS_TO_TICKS(10));

    // --- Read conversion results ---
    uint16_t raw;
    ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Shift result if necessary (ADS1015 uses 12-bit, ADS1115 uses 16-bit)
    return raw >> ads_i2c_handle->m_bitShift;
}

// read Oneshot single-ended channel with comparator.
uint16_t ADS_Read_Oneshot_Comparator_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle, 
												ads_channel_t single_channel,
												comparator_mode_t compMode,
												comparator_output_polarity_t compPol,
												comparator_latch_t compLat,
												comparator_queue_t compQue) // read datasheet, section 7.3.7, page 16, block 3.
{
    // Build config word
    uint16_t config = 0;

    config |= ads_i2c_handle->m_gain;                    	// PGA bits
	config |= ads_i2c_handle->m_datarate;					// Set datarate.
    config |= ADS1XXX_REG_CONFIG_MODE_SINGLE; 	// single-shot conversion mode

    // Set comparator mode/pol/lat/queue
    config |= compMode;
    config |= compPol;
    config |= compLat;
    config |= compQue;

    // Set Single-End Channel
    config |= single_channel;

    // Set 'start conversion' bit (OS = 1)
    config |= ADS1XXX_REG_CONFIG_OS_SINGLE;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Wait for conversion.
    vTaskDelay(pdMS_TO_TICKS(10));

    // --- Read conversion results ---
    uint16_t raw;
    ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Shift result if necessary (ADS1015 uses 12-bit, ADS1115 uses 16-bit)
    return raw >> ads_i2c_handle->m_bitShift;
}

// read Oneshot differential channel.
int16_t ADS_Read_Oneshot_Normal_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_channel_t diff_channel) {
	// Start with default values
	uint16_t config = 0;
	config =
		ADS1XXX_REG_CONFIG_CQUE_NONE 	|   // Disable the comparator (default val)
		ADS1XXX_REG_CONFIG_CLAT_NONLAT 	|  	// Non-latching (default val)
		ADS1XXX_REG_CONFIG_CPOL_ACTVLOW | 	// Alert/Rdy active low   (default val)
		ADS1XXX_REG_CONFIG_CMODE_TRAD;	 	// Traditional comparator (default val)

	// Set PGA/voltage range
	config |= ads_i2c_handle->m_gain;

	// Set datarate.
	config |= ads_i2c_handle->m_datarate;

	// Set Oneshot mode.
	config |= ADS1XXX_REG_CONFIG_MODE_SINGLE;

	// Set Single channel.
	config |= diff_channel;

	// Set 'start single-conversion' bit
	config |= ADS1XXX_REG_CONFIG_OS_SINGLE;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Wait for conversion.
    vTaskDelay(pdMS_TO_TICKS(10));

    // --- Read conversion results ---
    uint16_t raw;
    ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

	if (ads_i2c_handle->m_bitShift == 0) {
		return (int16_t) raw;
	} else {
		// Shift 12-bit results right 4 bits for the ADS1015,
		// making sure we keep the sign bit intact
		if (raw > 0x07FF) {
			// negative number - extend the sign to 16th bit
			raw |= 0xF000;
		}
		return (int16_t) raw;
	}
}

// read Oneshot differential channel with comparator.
int16_t ADS_Read_Oneshot_Comparator_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle,
												ads_channel_t diff_channel,
												comparator_mode_t compMode,
												comparator_output_polarity_t compPol,
												comparator_latch_t compLat,
												comparator_queue_t compQue) // read datasheet, section 7.3.7, page 16, block 3.
{
    // Build config word
    uint16_t config = 0;

    config |= ads_i2c_handle->m_gain;           // PGA bits
	config |= ads_i2c_handle->m_datarate;		// Set datarate.
    config |= ADS1XXX_REG_CONFIG_MODE_SINGLE; 	// single-shot conversion mode

    // Set comparator parameters: mode/pol/lat/queue
    config |= compMode;
    config |= compPol;
    config |= compLat;
    config |= compQue;

    // Set Single-End Channel
    config |= diff_channel;

    // Set 'start conversion' bit (OS = 1)
    config |= ADS1XXX_REG_CONFIG_OS_SINGLE;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Wait for conversion.
    vTaskDelay(pdMS_TO_TICKS(10));

    // --- Read conversion results ---
    uint16_t raw;
    ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // shift and convert value (if needed).
	if (ads_i2c_handle->m_bitShift == 0) {
		return (int16_t) raw;
	} else {
		// Shift 12-bit results right 4 bits for the ADS1015,
		// making sure we keep the sign bit intact
		if (raw > 0x07FF) {
			// negative number - extend the sign to 16th bit
			raw |= 0xF000;
		}
		return (int16_t) raw;
	}
}

// Set Continuous mode for module.
void ADS_Set_Mode_ADC_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_channel_t channel) {
	// Start with default values
	uint16_t config = 0;
	config =
		ADS1XXX_REG_CONFIG_CQUE_NONE 	|   // Disable the comparator (default val)
		ADS1XXX_REG_CONFIG_CLAT_NONLAT 	|  	// Non-latching (default val)
		ADS1XXX_REG_CONFIG_CPOL_ACTVLOW | 	// Alert/Rdy active low   (default val)
		ADS1XXX_REG_CONFIG_CMODE_TRAD;	 	// Traditional comparator (default val)

	// Set PGA/voltage range
	config |= ads_i2c_handle->m_gain;

	// Set datarate.
	config |= ads_i2c_handle->m_datarate;

	// Set Oneshot mode.
	config |= ADS1XXX_REG_CONFIG_MODE_CONTIN;

	// Set Single channel.
	config |= channel;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        ESP_LOGE(ADS1XXX_TAG, "fail to set Continuous mode for ADS module.");
    }
}

// Enable the Comparator mode.
void ADS_Enable_Comparator_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle, 
                                    comparator_mode_t comp_mode,
                                    comparator_output_polarity_t comp_pol,
                                    comparator_latch_t comp_latch,
                                    comparator_queue_t comp_queue) {
	// Start with default values
	uint16_t config = 0;

	// Set Comparator mode.
	config |= comp_mode;

	// Set comparator ouput polarity for ALRT Pin.
	config |= comp_pol;

	// Set comparator latch config for ALRT Pin.
	config |= comp_latch;

	// Set comparator queue value. User should read datasheet for more information about this.
	config |= comp_queue;

	// Set PGA/voltage range
	config |= ads_i2c_handle->m_gain;

	// Set datarate.
	config |= ads_i2c_handle->m_datarate;

	// Set Oneshot mode.
	config |= ADS1XXX_REG_CONFIG_MODE_CONTIN;

    // --- Write config to ADC ---
    esp_err_t ret = ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
    if (ret != ESP_OK) {
        // handle error if needed
        ESP_LOGE(ADS1XXX_TAG, "fail to enable Comparator mode in ADS module.");
    }
}

// Disable Comparator in Continuous mode.
void ADS_Disable_Comparator_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle) {
	// read the previous config info.
    uint16_t config;
    ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, &config);

	// Reset comparator config to default
	config |=
	ADS1XXX_REG_CONFIG_CQUE_NONE 	|   // Disable the comparator (default val)
	ADS1XXX_REG_CONFIG_CLAT_NONLAT 	|  	// Non-latching (default val)
	ADS1XXX_REG_CONFIG_CPOL_ACTVLOW | 	// Alert/Rdy active low   (default val)
	ADS1XXX_REG_CONFIG_CMODE_TRAD;	 	// Traditional comparator (default val)

	// Write config register to the ADC
	ADS_writeRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONFIG, config);
}



// Read ADC value in Continuous mode.
uint16_t ADS_Read_ADC_Continuous_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle) {
	// Read the conversion results
	// Shift results right with corresponding bits of each module type.
    uint16_t raw;
    esp_err_t ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

    // Shift result if necessary (ADS1015 uses 12-bit, ADS1115 uses 16-bit)
    return raw >> ads_i2c_handle->m_bitShift;
}

// Since the differential value can be negative or positive, so the type should be int16_t.
int16_t ADS_Read_ADC_Continuous_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle) {
	// Read the conversion results
	// Shift results right with corresponding bits of each module type.
    uint16_t raw;
    esp_err_t ret = ADS_readRegister(ads_i2c_handle->ads_device_handle, ADS1XXX_REG_POINTER_CONVERSION, &raw);
    if (ret != ESP_OK) {
        // handle error if needed
        return 0xFFFF; // return invalid value
    }

	if (ads_i2c_handle->m_bitShift == 0) {
		return (int16_t) raw;
	} else {
		// Shift 12-bit results right 4 bits for the ADS1015,
		// making sure we keep the sign bit intact
		if (raw > 0x07FF) {
			// negative number - extend the sign to 16th bit
			raw |= 0xF000;
		}
		return (int16_t) raw;
	}
}
