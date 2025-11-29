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

#ifndef _ADS1XXX_I2C_H_
#define _ADS1XXX_I2C_H_

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/i2c_master.h"
#include "driver/gpio.h"

#include "esp_err.h"
#include "esp_log.h"

#define ADS1XXX_TAG                 "ADS1XXX_I2C"

// I2C configuration. Recommended GPIO Pin for SDA and SCL.
#define I2C_MASTER_SDA_IO           GPIO_NUM_21
#define I2C_MASTER_SCL_IO           GPIO_NUM_19
#define I2C_MASTER_PORT             1

// Macros for Master Frequency Clock.
#define FREQ_STANDARD_MODE			100000
#define FREQ_FAST_MODE				400000

// Choose Freqency Mode.
#define FREQ_HZ_MODE				FREQ_FAST_MODE
#if FREQ_HZ_MODE == FREQ_STANDARD_MODE
	#define I2C_MASTER_FREQ_HZ          100000
#elif FREQ_HZ_MODE == FREQ_FAST_MODE
	#define I2C_MASTER_FREQ_HZ          400000
#endif

/*=========================================================================
    I2C DEVICE ADDRESS/BITS - Connect the following pin to ADDR
    -----------------------------------------------------------------------*/
#define ADS_ADDR_GND 					(0x48) ///< 1001 000 (ADDR -> GND)
#define ADS_ADDR_VDD 					(0x49) ///< 1001 001 (ADDR -> VDD)
#define ADS_ADDR_SDA 					(0x4A) ///< 1001 010 (ADDR -> SDA)
#define ADS_ADDR_SCL 					(0x4B) ///< 1001 011 (ADDR -> SCL)
/*=========================================================================*/

/*=========================================================================
    CONVERSION DELAY (in mS)
    -----------------------------------------------------------------------*/
#define ADS101X_CONVERSIONDELAY 		(1) ///< Conversion delay for ADS101x in ms
#define ADS111X_CONVERSIONDELAY 		(8) ///< Conversion delay for ADS111x in ms
/*=========================================================================*/

/*=========================================================================
    POINTER REGISTER (can be used for both modules type)
    -----------------------------------------------------------------------*/
#define ADS1XXX_REG_POINTER_CONVERSION 	(0x00)  ///< Conversion Register
#define ADS1XXX_REG_POINTER_CONFIG 		(0x01)  ///< Configuration Register
#define ADS1XXX_REG_POINTER_LOWTHRESH 	(0x02) 	///< Low threshold Register
#define ADS1XXX_REG_POINTER_HITHRESH 	(0x03)  ///< High threshold Register
/*=========================================================================*/



/*=========================================================================
    CONFIG REGISTER
    -----------------------------------------------------------------------*/
/*
 * Bit 15: OS - Operating Status Mask (R/W).
 * Note: This bit can only be written in power-down mode.
 * */
// Write Status:
#define ADS1XXX_REG_CONFIG_OS_NO_EFFECT (0x0000) ///< No written anything to this bit.
#define ADS1XXX_REG_CONFIG_OS_SINGLE  	(0x8000) ///< Write: Set to start a single-conversion

// Read Status:
#define ADS1XXX_REG_CONFIG_OS_BUSY 		(0x0000) ///< Read: Bit = 0 when conversion is in progress
#define ADS1XXX_REG_CONFIG_OS_NOTBUSY   (0x8000) ///< Read: Bit = 1 when device is not performing a conversion



/*
 * Bit 14 - 12: Input multiplexer configuration.
 * Note:
 * - Only be used for ADS1015 or ADS1115.
 * - Can be shared between 2 types of modules.
 * - These bits serve no function on the ADS1113 and ADS1114. ADS1113 and
 * ADS1114 always use inputs AINP = AIN0 and AINN = AIN1. Equivalent to ADS1013/4.
 * */
#define ADS1XXX_REG_CONFIG_MUX_DIFF_0_1 (0x0000) ///< Differential P = AIN0, N = AIN1 (default)
#define ADS1XXX_REG_CONFIG_MUX_DIFF_0_3 (0x1000) ///< Differential P = AIN0, N = AIN3
#define ADS1XXX_REG_CONFIG_MUX_DIFF_1_3 (0x2000) ///< Differential P = AIN1, N = AIN3
#define ADS1XXX_REG_CONFIG_MUX_DIFF_2_3 (0x3000) ///< Differential P = AIN2, N = AIN3
#define ADS1XXX_REG_CONFIG_MUX_SINGLE_0 (0x4000) ///< Single-ended AIN0 -- P = AIN0, N = GND
#define ADS1XXX_REG_CONFIG_MUX_SINGLE_1 (0x5000) ///< Single-ended AIN1 -- P = AIN1, N = GND
#define ADS1XXX_REG_CONFIG_MUX_SINGLE_2 (0x6000) ///< Single-ended AIN2 -- P = AIN2, N = GND
#define ADS1XXX_REG_CONFIG_MUX_SINGLE_3 (0x7000) ///< Single-ended AIN3 -- P = AIN3, N = GND



/*
 * Bit 11 - 9: Programmable gain amplifier configuration.
 * Note: Can be shared between 2 types of modules.
 * */
#define ADS1XXX_REG_CONFIG_PGA_6_144V 	(0x0000) ///< +/-6.144V range = Gain 2/3
#define ADS1XXX_REG_CONFIG_PGA_4_096V 	(0x0200) ///< +/-4.096V range = Gain 1
#define ADS1XXX_REG_CONFIG_PGA_2_048V 	(0x0400) ///< +/-2.048V range = Gain 2 (default)
#define ADS1XXX_REG_CONFIG_PGA_1_024V 	(0x0600) ///< +/-1.024V range = Gain 4
#define ADS1XXX_REG_CONFIG_PGA_0_512V 	(0x0800) ///< +/-0.512V range = Gain 8
#define ADS1XXX_REG_CONFIG_PGA_0_256V 	(0x0A00) ///< +/-0.256V range = Gain 16



/*
 * Bit 8: Device operating mode.
 * Note: Can be shared between 2 types of modules.
 * */
#define ADS1XXX_REG_CONFIG_MODE_CONTIN 	(0x0000) ///< Continuous conversion mode
#define ADS1XXX_REG_CONFIG_MODE_SINGLE  (0x0100) ///< Power-down, or single-shot mode (default)



// Bit 7 - 5: Data rate.
// Macros for ADS101x module.
#define ADS101X_REG_CONFIG_DR_128SPS 	(0x0000) ///< 000b - 128 samples per second
#define ADS101X_REG_CONFIG_DR_250SPS 	(0x0020) ///< 001b - 250 samples per second
#define ADS101X_REG_CONFIG_DR_490SPS 	(0x0040) ///< 010b - 490 samples per second
#define ADS101X_REG_CONFIG_DR_920SPS 	(0x0060) ///< 011b - 920 samples per second
#define ADS101X_REG_CONFIG_DR_1600SPS 	(0x0080) ///< 100b - 1600 samples per second (default)
#define ADS101X_REG_CONFIG_DR_2400SPS 	(0x00A0) ///< 101b - 2400 samples per second
#define ADS101X_REG_CONFIG_DR_3300SPS 	(0x00C0) ///< 110b - 3300 samples per second

// Macros for ADS111x module.
#define ADS111X_REG_CONFIG_DR_8SPS     	(0x0000)  // 000b - 8 samples per second.
#define ADS111X_REG_CONFIG_DR_16SPS    	(0x0020)  // 001b - 16 samples per second.
#define ADS111X_REG_CONFIG_DR_32SPS    	(0x0040)  // 010b - 32 samples per second.
#define ADS111X_REG_CONFIG_DR_64SPS    	(0x0060)  // 011b - 64 samples per second.
#define ADS111X_REG_CONFIG_DR_128SPS   	(0x0080)  // 100b - 128 samples per second. (default)
#define ADS111X_REG_CONFIG_DR_250SPS   	(0x00A0)  // 101b - 250 samples per second.
#define ADS111X_REG_CONFIG_DR_475SPS   	(0x00C0)  // 110b - 475 samples per second.
#define ADS111X_REG_CONFIG_DR_860SPS   	(0x00E0)  // 111b - 860 samples per second.



/*
 * Bit 4: Comparator mode (Only for ADS1014, ADS 1015, or ADS 1114, ADS1115).
 * NOTE:
 * - This bit only works for the modules which are listed above, otherwise it has no function.
 * - Can be used for both types of module.
 * */
#define ADS1XXX_REG_CONFIG_CMODE_TRAD 	(0x0000) ///< Traditional comparator with hysteresis (default)
#define ADS1XXX_REG_CONFIG_CMODE_WINDOW (0x0010) ///< Window comparator



/*
 * Bit 3: Comparator polarity (Only for ADS1014, ADS 1015, or ADS 1114, ADS1115).
 * NOTE:
 * - This bit only works for the modules which are listed above, otherwise it has no function.
 * - Can be used for both types of module.
 * */
#define ADS1XXX_REG_CONFIG_CPOL_ACTVLOW (0x0000) ///< ALERT/RDY pin is low when module actives (default)
#define ADS1XXX_REG_CONFIG_CPOL_ACTVHI  (0x0008) ///< ALERT/RDY pin is high when module actives



/*
 * Bit 2:  Latching comparator (Only for ADS1014, ADS 1015, or ADS 1114, ADS1115).
 * NOTE:
 * - This bit only works for the modules which are listed above, otherwise it has no function.
 * - Can be used for both types of module.
 * */
#define ADS1XXX_REG_CONFIG_CLAT_NONLAT 	(0x0000) ///< Non-latching comparator (default)
#define ADS1XXX_REG_CONFIG_CLAT_LATCH 	(0x0004) ///< Latching comparator



/*
 * Bit 1 - 0: Comparator queue and disable (Only for ADS1014, ADS 1015, or ADS 1114, ADS1115).
 * NOTE:
 * - This bit only works for the modules which are listed above, otherwise it has no function.
 * - Can be used for both types of module.
 * */
#define ADS1XXX_REG_CONFIG_CQUE_1CONV   (0x0000) ///< Assert ALERT/RDY after one conversions
#define ADS1XXX_REG_CONFIG_CQUE_2CONV   (0x0001) ///< Assert ALERT/RDY after two conversions
#define ADS1XXX_REG_CONFIG_CQUE_4CONV   (0x0002) ///< Assert ALERT/RDY after four conversions
#define ADS1XXX_REG_CONFIG_CQUE_NONE    (0x0003) ///< Disable the comparator and put ALERT/RDY in high state (default)
/*=========================================================================*/

/* Device Address */
typedef enum {
	ADDR_GND = ADS_ADDR_GND,
	ADDR_VDD = ADS_ADDR_VDD,
	ADDR_SDA = ADS_ADDR_SDA,
	ADDR_SCL = ADS_ADDR_SCL
} ads_i2c_addr_t;

/* Gain settings */
typedef enum {
  GAIN_TWOTHIRDS = ADS1XXX_REG_CONFIG_PGA_6_144V,
  GAIN_ONE = ADS1XXX_REG_CONFIG_PGA_4_096V,
  GAIN_TWO = ADS1XXX_REG_CONFIG_PGA_2_048V,
  GAIN_FOUR = ADS1XXX_REG_CONFIG_PGA_1_024V,
  GAIN_EIGHT = ADS1XXX_REG_CONFIG_PGA_0_512V,
  GAIN_SIXTEEN = ADS1XXX_REG_CONFIG_PGA_0_256V,
  GAIN_DEFAULT = GAIN_TWOTHIRDS
} adsGain_t;

/* Data rate */
typedef enum {
	// Datarate for ADS101x module.
	ADS101X_DR_128SPS = ADS101X_REG_CONFIG_DR_128SPS,
	ADS101X_DR_250SPS = ADS101X_REG_CONFIG_DR_250SPS,
	ADS101X_DR_490SPS = ADS101X_REG_CONFIG_DR_490SPS,
	ADS101X_DR_920SPS = ADS101X_REG_CONFIG_DR_920SPS,
	ADS101X_DR_1600SPS = ADS101X_REG_CONFIG_DR_1600SPS, // Default
	ADS101X_DR_2400SPS = ADS101X_REG_CONFIG_DR_2400SPS,
	ADS101X_DR_3300SPS = ADS101X_REG_CONFIG_DR_3300SPS,

	// Datarate for ADS111x module.
	ADS111X_DR_8SPS = ADS111X_REG_CONFIG_DR_8SPS,
	ADS111X_DR_16SPS = ADS111X_REG_CONFIG_DR_16SPS,
	ADS111X_DR_32SPS = ADS111X_REG_CONFIG_DR_32SPS,
	ADS111X_DR_64SPS = ADS111X_REG_CONFIG_DR_64SPS,
	ADS111X_DR_128SPS = ADS111X_REG_CONFIG_DR_128SPS, // Default
	ADS111X_DR_250SPS = ADS111X_REG_CONFIG_DR_250SPS,
	ADS111X_DR_475SPS = ADS111X_REG_CONFIG_DR_475SPS,
	ADS111X_DR_860SPS = ADS111X_REG_CONFIG_DR_860SPS,
} ads_datarate_t;

/* Channel */
typedef enum {
	// Single channel.
	CHANNEL_0_SINGLE = ADS1XXX_REG_CONFIG_MUX_SINGLE_0,
	CHANNEL_1_SINGLE = ADS1XXX_REG_CONFIG_MUX_SINGLE_1,
	CHANNEL_2_SINGLE = ADS1XXX_REG_CONFIG_MUX_SINGLE_2,
	CHANNEL_3_SINGLE = ADS1XXX_REG_CONFIG_MUX_SINGLE_3,

	// Differential channel.
	CHANNEL_DIFFERENTIAL_0_1 = ADS1XXX_REG_CONFIG_MUX_DIFF_0_1,
	CHANNEL_DIFFERENTIAL_0_3 = ADS1XXX_REG_CONFIG_MUX_DIFF_0_3,
	CHANNEL_DIFFERENTIAL_1_3 = ADS1XXX_REG_CONFIG_MUX_DIFF_1_3,
	CHANNEL_DIFFERENTIAL_2_3 = ADS1XXX_REG_CONFIG_MUX_DIFF_2_3,
} ads_channel_t;

/* Module Type */
typedef enum {
	ADS1115_MODULE = 0,
	ADS1015_MODULE = 1
} module_type_t;

typedef enum {
	ADS_LOW_THRESHOLD = 0,
	ADS_HIGH_THRESHOLD = 1,
} ads_threshold_type_t;

/* comparator mode */
typedef enum {
	COMP_MODE_TRADITIONAL = ADS1XXX_REG_CONFIG_CMODE_TRAD,
	COMP_MODE_WINDOW = ADS1XXX_REG_CONFIG_CMODE_WINDOW
} comparator_mode_t;

/* comparator output polarity of ALRT pin when the module is running */
typedef enum {
	COMP_POL_HIGH = ADS1XXX_REG_CONFIG_CPOL_ACTVHI, 	// Output of ALRT pin when running is High.
	COMP_POL_LOW = ADS1XXX_REG_CONFIG_CPOL_ACTVLOW		// Output of ALRT pin when running is Low.
} comparator_output_polarity_t;

/* comparator latching mode for ALRT pin */
typedef enum {
	COMP_LATC_EN = ADS1XXX_REG_CONFIG_CLAT_LATCH, 	// Enable latching.
	COMP_LATC_DIS = ADS1XXX_REG_CONFIG_CLAT_NONLAT 	// Disable Latching.
} comparator_latch_t;

// this parameter will set the module to wait until the numbers of conversion have the value exceed the threshold, then trigger the ALRT pin.
// User should read more information in datasheet, section 7.3.7, page 16, block 3.
typedef enum {
	QUEUE_1_CONV = ADS1XXX_REG_CONFIG_CQUE_1CONV,	// wait 1 converstion
	QUEUE_2_CONV = ADS1XXX_REG_CONFIG_CQUE_2CONV,	// wait 2 converstion
	QUEUE_4_CONV = ADS1XXX_REG_CONFIG_CQUE_4CONV, 	// wait 4 converstion
	QUEUE_DISABLE = ADS1XXX_REG_CONFIG_CQUE_NONE,	// Disable this function.
} comparator_queue_t;

/* Basic Configuration Struct */
typedef struct {
    i2c_master_dev_handle_t ads_device_handle;  ///< I2C Device handle.
	uint16_t m_i2cAddress;                      ///< ADS device address on I2C bus (shifted left by 1 for HAL)
	uint32_t m_conversionDelay;                 ///< ms to wait after conversion start
	uint8_t m_bitShift;                         ///< ADS1015 needs right shift by 4 bits (12-bit), ADS1115 = 0 (16-bit)
	adsGain_t m_gain;                           ///< ADC gain setting for voltage measurement
	ads_datarate_t m_datarate;	                ///< ADS datarate.
}ads1xxx_i2c_handle_t;


/**
 * Function prototype for initialize the I2C Master Bus.
 * for ESP IDF version 5.3.1, user have to init I2C master and device bus,and this action can not be done more than once.
 * So this function must be defined with "weak" keyword, 
 * if you use multiple I2C devices, that each device has their own master bus init function.
 */
__attribute__((weak)) void i2c_master_init(i2c_master_bus_handle_t *bus_handle);
__attribute__((weak)) void i2c_addr_check(i2c_master_bus_handle_t *bus_handle);



/**
 * @brief Initialize function for ADS Module. All the config parameters will be stored in ADS Configuration Struct.
 *
 * @note
 * - This function can be used for both ADS1115 or ADS1015 Module.
 * - Working Principle:
 * 		1 - Sets ADS Device address.
 * 		2 - Conversion delay = 1ms for ADS1015, 8ms for ADS1115.
 * 		3 - result will shift << 4 bits (12-bit valid data) for ADS1015, << 0 bits for ADS1115 (16-bit valid data).
 * 		4 - set gain range.
 * 		5 - Check if the ADS Module is ready for communicating or not.
 *
 * @param[in] bus_handle 			pointer to I2c Master Bus handle.
 * @param[in] ads_i2c_handle 		pointer to ADS Configuration Struct.
 * @param[in] module 				Module type, can be ADS101x or ADS111x.
 * @param[in] i2caddress 			Address which is selected for the ADS Module.
 * @param[in] gain					Gain range.
 * @param[in] datarate				Data rate for the ADS module.
 *
 * @retval 	  HAL_StatusTypeDef 	Status of device, which is ready for communication or not.
 * */
esp_err_t ADS1xx5_Basic_Init(i2c_master_bus_handle_t *bus_handle,
                            ads1xxx_i2c_handle_t *ads_i2c_handle,
                            module_type_t module,
                            ads_i2c_addr_t i2cAddress,
                            adsGain_t gain,
                            ads_datarate_t datarate);



/**
 * @brief Set gain range for the module.
 *
 * @param[in] i2c 	pointer to ADS Configuration Struct.
 * @param[in] gain 	value
 *
 * Gain range:
 *                                                  Module type:
 *                                                ADS1015  ADS1115
 * Macro                                          -------  -------
 * GAIN_TWOTHIRDS   2/3x gain +/- 6.144V  1 bit = 3mV      0.1875mV (default)
 * GAIN_ONE         1x gain   +/- 4.096V  1 bit = 2mV      0.125mV
 * GAIN_TWO         2x gain   +/- 2.048V  1 bit = 1mV      0.0625mV
 * GAIN_FOUR        4x gain   +/- 1.024V  1 bit = 0.5mV    0.03125mV
 * GAIN_EIGHT       8x gain   +/- 0.512V  1 bit = 0.25mV   0.015625mV
 * GAIN_SIXTEEN     16x gain  +/- 0.256V  1 bit = 0.125mV  0.0078125mV
 *
 * @note
 * - The ADC input range (or gain) can be changed via the following
 * functions, but be careful never to exceed VDD +0.3V max, or to
 * exceed the upper and lower limits if you adjust the input range!
 * - Setting these values incorrectly may destroy your ADC!
 */
void ADS_Set_Gain(ads1xxx_i2c_handle_t *ads_i2c_handle, adsGain_t gain);

/**
 * @brief get the gain setting.
 * @param[in] 	i2c 		pointer to ADS Configuration Struct
 * @retval 		adsGain_t 	current gain value
 */
adsGain_t ADS_Get_Gain(ads1xxx_i2c_handle_t *ads_i2c_handle);



/**
 * @brief Set Datarate for ADS module
 *
 * @param[in] i2c 		pointer to ADS Configuration Struct
 * @param[in] datarate 	datarate setup
 *
 * @note
 * - Although the bit value is the same (read the macros), but setup will be different between ADS101x and ADS111x module.
 * Datarate range:
 * - Macros for ADS111x module.
 * 		ADS101X_REG_CONFIG_DR_128SPS - 128 samples per second
 * 		ADS101X_REG_CONFIG_DR_250SPS - 250 samples per second
 * 		ADS101X_REG_CONFIG_DR_490SPS - 490 samples per second
 * 		ADS101X_REG_CONFIG_DR_920SPS - 920 samples per second
 * 		ADS101X_REG_CONFIG_DR_1600SPS - 1600 samples per second (default)
 * 		ADS101X_REG_CONFIG_DR_2400SPS - 2400 samples per second
 * 		ADS101X_REG_CONFIG_DR_3300SPS - 3300 samples per second
 *
 * Macros for ADS111x module.
 * 		ADS111X_REG_CONFIG_DR_8SPS - 8 samples per second.
 * 		ADS111X_REG_CONFIG_DR_16SPS - 16 samples per second.
 * 		ADS111X_REG_CONFIG_DR_32SPS - 32 samples per second.
 * 		ADS111X_REG_CONFIG_DR_64SPS - 64 samples per second.
 * 		ADS111X_REG_CONFIG_DR_128SPS - 128 samples per second. (default)
 * 		ADS111X_REG_CONFIG_DR_250SPS - 250 samples per second.
 * 		ADS111X_REG_CONFIG_DR_475SPS - 475 samples per second.
 * 		ADS111X_REG_CONFIG_DR_860SPS - 860 samples per second.
 */
void ADS_Set_Datarate(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_datarate_t datarate);

/**
 * @brief get the current datarate.
 * @param[in] 	i2c 			pointer to ADS Configuration Struct
 * @retval 		ads_datarate_t 	current datarate
 */
ads_datarate_t ADS_Get_Datarate(ads1xxx_i2c_handle_t *ads_i2c_handle);



/**
 * @brief Set the threshold range for ADS Module.
 *
 * @param[in] i2c 			pointer to ADS Configuration Struct.
 * @param[in] thres_type 	threshold type - can be maximum or minimum threshold.
 * @param[in] thres_val 	threshold value.
 *
 * @note
 * - If not set, comparator will use default value in register:
 * 	+) Low_Threshold: 0x8000
 * 	+) High_Threshold: 0x7FFF
 */
void ADS_Set_Threshold(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_threshold_type_t thres_type, int16_t thres_val);

/**
 * @brief Get the current threshold value.
 *
 * @param[in] 	i2c 			pointer to ADS Configuration Struct.
 * @param[in] 	thres_type 		threshold type.
 *
 * @retval 		int16_t			threshold value.
 * */
int16_t ADS_Get_Threshold(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_threshold_type_t thres_type);



/**
 * @brief Read ADC Value single specific ADC channel.
 *
 * @note
 * - basically this is measurement voltage between a single ADC pin vs GND - 0V.
 * - Steps:
 *		1. Build config word
 *		2. Select channel MUX
 *		3. Start conversion
 *		4. Delay for conversion (1ms for ADS101x, 8ms for ADS111x)
 *		5. Read conversion result register
 *		6. Apply bit shift (if yes)
 *
 * @param[in] i2c 				pointer to ADS Configuration Struct
 * @param[in] single_channel 	ADS Single Channel.
 *
 * @retval 	  uint16_t 			ADC Single-Channel value.
 * */
uint16_t ADS_Read_Oneshot_Normal_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_channel_t single_channel);

/**
 * @brief Start a single-shot Comparator measurement.
 * Conversion value will be compared to threshold range, in order to trigger interrupt signal on ALRT Pin or not.
 *
 * @param[in] ads_i2c_handle 	pointer to ADS Configuration Struct
 * @param[in] single_channel 	single-ended channel
 * @param[in] compMode 			comparator mode
 * @param[in] compPol 			output logic of ALRT pin when the module in working mode.
 * @param[in] compLat 			Latching flag for logic level of ALRT pin
 * @param[in] compQue 			Comparator Queue - number of conversions must be compared, before decision about triggering interrupt signal.
 *
 * @retval uint16_t conversion value
 *
 * @note
 * - ALERT/RDY pin will triggers an interrupt signal when result > high_threshold or < low_threshold.
 * - User should read datasheet, section 7.3.7, page 16 for more information.
*/
uint16_t ADS_Read_Oneshot_Comparator_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle,
												ads_channel_t single_channel,
												comparator_mode_t compMode,
												comparator_output_polarity_t compPol,
												comparator_latch_t compLat,
												comparator_queue_t compQue);

/**
 * @brief
 * - Reads the conversion results, measuring the voltage difference between the P (AIN0) and N (AIN1) input.
 * - Basically, this measurements the voltage difference between two input pins, instead of measuring each pin relative to GND.
 *
 * @param[in] i2c 		pointer to ADS Configuration Struct
 * @param[in] channel 	differential channel
 *
 * @retval 	  int16_t 	differential value.
 *
 * @note this measurement will generates a signed value since the difference can be either positive or negative.
 */
int16_t ADS_Read_Oneshot_Normal_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_channel_t diff_channel);

/**
 * @brief read Oneshot conversion with Differential Channel.
 *
 * @param[in] i2c 			pointer to ADS Configuration Struct.
 * @param[in] diff_channel 	differential channel.
 * @param[in] compMode 		comparator mode.
 * @param[in] compPol 		ALRT pin output polarity.
 * @param[in] compLat 		ALRT output latching flag.
 * @param[in] compQue 		number of conversion must be exceed the threshold, before triggering the ALRT pin.
 *
 * @retval 	  int16_t 		differential ADC value. Because the value can be signed.
 */
int16_t ADS_Read_Oneshot_Comparator_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle,
												ads_channel_t diff_channel,
												comparator_mode_t compMode,
												comparator_output_polarity_t compPol,
												comparator_latch_t compLat,
												comparator_queue_t compQue);



/**
 * @brief set the continuous mode for module.
 *
 * @param[in] i2c		pointer to ADS Configuration Struct
 * @param[in] channel	channel which should be run in continuous mode.
 * 
 * @note This function can be used for both Single-Ended Channel, or Differential Channel.
 * */
void ADS_Set_Mode_ADC_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle, ads_channel_t channel);



/**
 * @brief Enable Comparator in Continuous.
 *
 * @param[in] i2c 			pointer to ADS Configuration Struct.
 * @param[in] comp_mode 	Comparator mode.
 * @param[in] comp_pol 		output polarity of ALRT pin.
 * @param[in] comp_latch 	ALRT output Latching flag.
 * @param[in] comp_queue 	number of converstion should be exceed the threshold, before the ALRT pin is triggered.
 *
 * @note
 * - This function is only effective for Continuous mode,
 * because default mode of module is Oneshot - also power-down mode, whenever goes to power-up mode (continuous mode),
 * all the bits will be reset.
 * 
 * - If user use Comparator, this function must be called behind "ADS_Set_Mode_ADC_Continuous()".
 * 
 * - read more in datasheet:
 * 	+) ADS1115 Datasheet, session 7.4.1, page 18.
 * 	+) ADS101x Datasheet, Session "OPERATING MODES" and "RESET AND POWER-UP", page 11.
 */
void ADS_Enable_Comparator_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle,
                                    comparator_mode_t comp_mode,
                                    comparator_output_polarity_t comp_pol,
                                    comparator_latch_t comp_latch,
                                    comparator_queue_t comp_queue);

/**
 * @brief Disable the Comparator in Continuous mode.
 * @param[in] i2c pointer to ADS Configuration Struct.
 * @note This function only effective in Continuous mode.
 */
void ADS_Disable_Comparator_Continuous(ads1xxx_i2c_handle_t *ads_i2c_handle);



/**
 * @brief read ADC value when the module runs in continuous mode.
 * @param[in] 	i2c 		pointer to ADS Configuration Struct
 * @retval 		uint16_t 	conversion value
 * */
uint16_t ADS_Read_ADC_Continuous_Single_Ended(ads1xxx_i2c_handle_t *ads_i2c_handle);

/**
 * @brief read ADC value when the module runs in continuous mode.
 * @param[in] 	i2c 		pointer to ADS Configuration Struct
 * @retval 		int16_t 	conversion value
 * @note
 * - This function is different from
 * */
int16_t ADS_Read_ADC_Continuous_Differential(ads1xxx_i2c_handle_t *ads_i2c_handle);



#endif
