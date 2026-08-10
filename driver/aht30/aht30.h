#ifndef __AHT30_H__
#define __AHT30_H__

#include <stdbool.h>
#include <stdint.h>

#if defined (STM32F40_41xxx)

#include "stm32f4xx.h"

typedef   GPIO_TypeDef*   AHT30_GPIO_Port_t;
typedef   I2C_TypeDef*    AHT30_I2C_Port_t;

#endif

typedef struct aht30_t
{
    AHT30_GPIO_Port_t      gpio_port;
    AHT30_I2C_Port_t       i2c_port;
    uint16_t               SCL_Pin;
    uint16_t               SDA_Pin;
    uint8_t                SCL_PinSource;
    uint8_t                SDA_PinSource;
    uint8_t                I2C_AF;
    uint32_t               I2C_ClockSpeed;
    float                  temperature;
    float                  humidity;
    bool                   init;
} AHT30_t;

int aht30_init(AHT30_t *aht30, AHT30_GPIO_Port_t gpio_port, AHT30_I2C_Port_t i2c_port, 
	uint16_t scl_pin, uint16_t sda_pin, uint8_t scl_pin_source, uint8_t sda_pin_source, 
	uint8_t i2c_af, uint32_t i2c_clock_speed);
bool aht30_start_measurement(AHT30_t *aht30);
bool aht30_wait_for_measurement(AHT30_t *aht30);
bool aht30_read_measurement(AHT30_t *aht30, float *temperature, float *humidity);

#endif /* __AHT30_H__ */
