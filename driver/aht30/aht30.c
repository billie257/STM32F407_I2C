#include "aht30.h"
#include "delay.h"

#define   AHT30_DelayMs(t)   Delay_Ms(t)
#define   AHT30_DelayUs(t)   Delay_Us(t)

static bool aht30_write(AHT30_t *aht30, uint8_t data[], uint32_t length);
static bool aht30_read(AHT30_t *aht30, uint8_t data[], uint32_t length);
static bool aht30_is_ready(AHT30_t *aht30);

#if defined (STM32F40_41xxx)
// PB10 I2C2 SCL
// PB11 I2C2 SDA
// I2C2 100ul*1000ul

#include "stm32f4xx.h"

static bool AHT30_Hardware_Init(AHT30_t *aht30)
{
    // 1. 开启 GPIO 时钟
    if      (aht30->gpio_port == GPIOA) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); }
    else if (aht30->gpio_port == GPIOB) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); }
    else if (aht30->gpio_port == GPIOC) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); }
    else if (aht30->gpio_port == GPIOD) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE); }
    else if (aht30->gpio_port == GPIOE) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE); }
    else if (aht30->gpio_port == GPIOF) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE); }
    else if (aht30->gpio_port == GPIOG) { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE); }
    else return false;

    // 2. 开启 I2C 时钟
    if      (aht30->i2c_port == I2C1) { RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE); }
    else if (aht30->i2c_port == I2C2) { RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE); }
    else if (aht30->i2c_port == I2C3) { RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C3, ENABLE); }
    else return false;

    // 3. 配置 GPIO 复用开漏
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_OD;
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_UP; // 若板载无上拉，需改为 GPIO_PuPd_UP
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_Pin   = aht30->SCL_Pin | aht30->SDA_Pin;
    GPIO_Init(aht30->gpio_port, &GPIO_InitStruct);

    GPIO_PinAFConfig(aht30->gpio_port, aht30->SCL_PinSource, aht30->I2C_AF);
    GPIO_PinAFConfig(aht30->gpio_port, aht30->SDA_PinSource, aht30->I2C_AF);

    // 4. 配置 I2C 外设
    I2C_InitTypeDef I2C_InitStruct;
    I2C_StructInit(&I2C_InitStruct);
    I2C_InitStruct.I2C_Ack                 = I2C_Ack_Enable;
    I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_InitStruct.I2C_ClockSpeed          = aht30->I2C_ClockSpeed;
    I2C_InitStruct.I2C_DutyCycle           = I2C_DutyCycle_2;
    I2C_InitStruct.I2C_Mode                = I2C_Mode_I2C;
    I2C_InitStruct.I2C_OwnAddress1         = 0x00;  
    I2C_Init(aht30->i2c_port, &I2C_InitStruct);

    I2C_Cmd(aht30->i2c_port, ENABLE); // 别忘了开启 I2C 使能！
    return true;
}

#define I2C_CHECK_EVENT(aht30, EVENT, TIMEOUT) \
    do { \
        uint32_t timeout = TIMEOUT; \
        while (!I2C_CheckEvent((aht30)->i2c_port, EVENT) && timeout > 0) { \
            AHT30_DelayUs(10); \
            timeout -= 10; \
        } \
        if (timeout <= 0) return false; \
    } while (0)

static bool aht30_write(AHT30_t *aht30, uint8_t data[], uint32_t length)
{
	I2C_AcknowledgeConfig(aht30->i2c_port, ENABLE);
	I2C_GenerateSTART(aht30->i2c_port, ENABLE);
	I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_MODE_SELECT, 1000);	
	I2C_Send7bitAddress(aht30->i2c_port, 0x70, I2C_Direction_Transmitter); 
	I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED, 1000);		
	for (uint32_t i = 0; i < length; i++)
	{
		I2C_SendData(aht30->i2c_port, data[i]); 
		I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_BYTE_TRANSMITTING, 1000);		
	}

	I2C_GenerateSTOP(aht30->i2c_port, ENABLE);
	return true;
}

static bool aht30_read(AHT30_t *aht30, uint8_t data[], uint32_t length)
{		
	I2C_AcknowledgeConfig(aht30->i2c_port, ENABLE);
	I2C_GenerateSTART(aht30->i2c_port, ENABLE);
	I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_MODE_SELECT, 1000);		
	I2C_Send7bitAddress(aht30->i2c_port, 0x70, I2C_Direction_Receiver); 
	I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED, 1000);

	if (length == 1)
	{
		I2C_AcknowledgeConfig(aht30->i2c_port, DISABLE);
		I2C_GenerateSTOP(aht30->i2c_port, ENABLE);
		I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_MODE_SELECT, 1000);
		data[0] = I2C_ReceiveData(aht30->i2c_port);
		return true;
	}
	else
	{
		for (uint32_t i = 0; i < length; i++)
		{
			if (i == length - 1)
			{
				I2C_AcknowledgeConfig(aht30->i2c_port, DISABLE);
				I2C_GenerateSTOP(aht30->i2c_port, ENABLE);
			}
			I2C_CHECK_EVENT(aht30, I2C_EVENT_MASTER_BYTE_RECEIVED, 1000);
			data[i] = I2C_ReceiveData(aht30->i2c_port);			
		}			
	}

	return true;
}

#endif

int aht30_init(AHT30_t *aht30, AHT30_GPIO_Port_t gpio_port, AHT30_I2C_Port_t i2c_port, 
	uint16_t scl_pin, uint16_t sda_pin, uint8_t scl_pin_source, uint8_t sda_pin_source, 
	uint8_t i2c_af, uint32_t i2c_clock_speed)				
{
	if (!aht30)  return -1;	
	
	aht30->gpio_port           = gpio_port;
	aht30->i2c_port            = i2c_port;
	aht30->SCL_Pin             = scl_pin;
	aht30->SDA_Pin             = sda_pin;
	aht30->SCL_PinSource       = scl_pin_source;
	aht30->SDA_PinSource       = sda_pin_source;
	aht30->I2C_AF              = i2c_af;
	aht30->I2C_ClockSpeed      = i2c_clock_speed;
	aht30->temperature         = 0.0;
	aht30->humidity            = 0.0;
	aht30->init                = true;

#if defined (STM32F40_41xxx)

	assert_param(IS_GPIO_ALL_PERIPH(gpio_port));
    assert_param(IS_I2C_ALL_PERIPH(i2c_port));

	if (!AHT30_Hardware_Init(aht30))  return -1;
#endif
	
	aht30->init = true;
	AHT30_DelayMs(40); // Wait for sensor to power up

	if (aht30_is_ready(aht30))  return 0;	
	
	if (!aht30_write(aht30, (uint8_t[]){0xBE, 0x08, 0x00}, 3))  return -2;
	
	for (uint32_t t = 0; t < 100; t++)
	{
		AHT30_DelayMs(1);
		if (aht30_is_ready(aht30))  return 0;	
	}
	
	return -3;
}

static bool aht30_read_status(AHT30_t *aht30, uint8_t *status)
{
	uint8_t cmd = 0x71;
	if (!aht30_write(aht30, &cmd, 1))
			return false;
	if (!aht30_read(aht30, status, 1))
			return false;
	return true;
}

static bool aht30_is_busy(AHT30_t *aht30)
{
	uint8_t status;
	if (!aht30_read_status(aht30, &status))
			return false;
	return (status & 0x80) != 0;
}

static bool aht30_is_ready(AHT30_t *aht30)
{
	uint8_t status;
	if (!aht30_read_status(aht30, &status))
			return false;
	return (status & 0x08) != 0;
}

bool aht30_start_measurement(AHT30_t *aht30)
{
	return aht30_write(aht30, (uint8_t[]){0xAC, 0x33, 0x00}, 3);		
}

bool aht30_wait_for_measurement(AHT30_t *aht30)
{
	for (uint32_t t = 0; t < 200; t++)
	{
		AHT30_DelayUs(1000);
		if (!aht30_is_busy(aht30))
		{
			return true;
		}
	}
	return false;
}

bool aht30_read_measurement(AHT30_t *aht30, float *temperature, float *humidity)
{
	uint8_t data[6];
	if (!aht30_read(aht30, data, 6))
			return false;
	
	uint32_t raw_humidity = ((uint32_t)data[1] << 12) | 
							((uint32_t)data[2] << 4) | 
							((uint32_t)(data[3] & 0xF0) >> 4);
	
	uint32_t raw_temperature = ((uint32_t)(data[3] & 0x0F) << 16) | 
							   ((uint32_t)data[4] << 8) | 
							   ((uint32_t)data[5]);
	
	*humidity =  (float)raw_humidity * 100.0f / (float)0x100000;
	*temperature =  (float)raw_temperature * 200.0f / (float)0x100000 - 50.0f;
	
	return true;
}
