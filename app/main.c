#include "main.h"

AHT30_t aht30;

int main(void)
{
	Delay_Init();
	uart_init();
	st7789_init();

	st7789_fill_color(0,0,79,319, RED);
	st7789_fill_color(80,0,159,319, GREEN);
	st7789_fill_color(160,0,239,319, BLUE);
	Delay_Ms(1000);
	st7789_fill_color(0,0,239,319, BLACK);

	st7789_write_string(0,0,"Good day!", WHITE, BLACK, &font16_maple);
	st7789_write_string(0,16,"Nice day!!", WHITE, BLACK, &font24_maple_bold);
	st7789_write_string(0,48,"Happy day!!!", WHITE, BLACK, &font32_maple_bold);

	st7789_write_string(0,142,"ÌìÆøÊ±ÖÓ", WHITE, BLACK, &font32_maple_bold);
	
	Delay_Ms(1000);
	st7789_fill_color(0,0,239,319, BLACK);

	int ret = aht30_init(&aht30, GPIOB, I2C2, GPIO_Pin_10, GPIO_Pin_11, GPIO_PinSource10,
	GPIO_PinSource11, GPIO_AF_I2C2, 100000ul);
	if (ret != 0)
	{
		printf("[DEBUG] ret: %d\r\n", ret);
	}

	float temperature, humidity;
	char temp[32];
	char humi[32];
	uint8_t failcount = 0;
	while(1)
	{
		if (failcount >= 10)
		{
			printf("[ERROR] aht30 failed %u times! Program stop!\r\n", failcount);
			break;
		}
		if (!aht30_start_measurement(&aht30))
		{
			printf("[ERROR] aht30 start measurement failed\r\n");
			failcount++;
			continue;
		}
		if (!aht30_wait_for_measurement(&aht30))
		{
			printf("[ERROR] aht30 measurement timeout!\r\n");
			failcount++;
			continue;;
		}
		if (!aht30_read_measurement(&aht30, &temperature, &humidity))
		{
			printf("[ERROR] aht30 read measurement failed\r\n");
			failcount++;
			continue;
		}
		failcount = 0;
		printf("temperature: %.2f, humidity:%.2f\r\n", temperature, humidity);
		snprintf(temp, sizeof(temp), "Temp: %5.1fC", temperature);
		snprintf(humi, sizeof(humi), "Humi: %5.1f%%", humidity);
		st7789_write_string(0, 0, temp, RED, GREEN, &font32_maple_bold);
		st7789_write_string(0, 32, humi, DARKBLUE, GREEN, &font32_maple_bold);
		Delay_Ms(1000);
	}
}
