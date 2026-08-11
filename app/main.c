#include "main.h"

TaskHandle_t AHT30Task_Handler;
TaskHandle_t GUITask_Handler;
AHT30_t aht30;

static char temp[32];
static char humi[32];
static uint8_t failcount = 0;
uint8_t show_buff[100];

/**
 * @brief   Task_AHT30
 * 
 * @param   pvParameters : 浼犲叆鍙傛暟(鏈敤鍒?
 */
void Task_AHT30(void *pvParameters)
{
	printf("[DEBUG] Task_AHT30 start!\r\n");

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
		if (!aht30_read_measurement(&aht30))
		{
			printf("[ERROR] aht30 read measurement failed\r\n");
			failcount++;
			continue;
		}
		failcount = 0;
		printf("temperature: %.2f, humidity:%.2f\r\n", aht30.temperature, aht30.humidity);
		snprintf(temp, sizeof(temp), "Temp: %5.1fC", aht30.temperature);
		snprintf(humi, sizeof(humi), "Humi: %5.1f%%", aht30.humidity);
		
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
}

void Task_GUI(void *pvParameters)
{
	printf("[DEBUG] Task_GUI start!\r\n");

	lv_init();
	lv_tick_set_cb(xTaskGetTickCount);
	lv_delay_set_cb(Delay_Ms);
	lv_port_disp_init();

	lv_obj_t *screen = lv_screen_active();
	lv_obj_set_style_bg_color(screen, lv_color_black(), 0);

	/* Title: maple 32px bold, "weather clock" in Chinese */
	lv_obj_t *title = lv_label_create(screen);
	lv_label_set_text(title, "\xE5\xA4\xA9\xE6\xB0\x94\xE6\x97\xB6\xE9\x92\x9F");
	lv_obj_set_style_text_font(title, &lv_font_maple_32_bold, 0);
	lv_obj_set_style_text_color(title, lv_color_hex(SKYAZURE), 0);
	lv_obj_set_align(title, LV_ALIGN_TOP_MID);
	lv_obj_set_y(title, 10);

	/* Subtitle: maple 24px bold, "indoor environment" in Chinese */
	lv_obj_t *subtitle = lv_label_create(screen);
	lv_label_set_text(subtitle, "\xE5\xAE\xA4\xE5\x86\x85\xE7\x8E\xAF\xE5\xA2\x83");
	lv_obj_set_style_text_font(subtitle, &lv_font_maple_24_bold, 0);
	lv_obj_set_style_text_color(subtitle, lv_color_hex(PEWTER), 0);
	lv_obj_set_align(subtitle, LV_ALIGN_TOP_MID);
	lv_obj_set_y(subtitle, 50);

	/* Temperature: maple 54px bold, ASCII only */
	lv_obj_t *temp_label = lv_label_create(screen);
	lv_obj_set_style_text_font(temp_label, &lv_font_maple_54_bold, 0);
	lv_obj_set_style_text_color(temp_label, lv_color_hex(CORAL), 0);
	lv_obj_set_pos(temp_label, 50, 100);

	/* Humidity: maple 54px bold, ASCII only */
	lv_obj_t *humi_label = lv_label_create(screen);
	lv_obj_set_style_text_font(humi_label, &lv_font_maple_54_bold, 0);
	lv_obj_set_style_text_color(humi_label, lv_color_hex(SAGE), 0);
	lv_obj_set_pos(humi_label, 50, 170);

	/* Units: maple 32px bold, ASCII + degree sign */
	lv_obj_t *temp_unit = lv_label_create(screen);
	lv_label_set_text(temp_unit, "\xC2\xB0" "C");
	lv_obj_set_style_text_font(temp_unit, &lv_font_maple_32_bold, 0);
	lv_obj_set_style_text_color(temp_unit, lv_color_hex(CORAL), 0);

	lv_obj_t *humi_unit = lv_label_create(screen);
	lv_label_set_text(humi_unit, "%");
	lv_obj_set_style_text_font(humi_unit, &lv_font_maple_32_bold, 0);
	lv_obj_set_style_text_color(humi_unit, lv_color_hex(SAGE), 0);

	/* Footer: maple 20px bold, weekday in Chinese */
	lv_obj_t *foot = lv_label_create(screen);
	lv_label_set_text(foot, "\xE6\x98\x9F\xE6\x9C\x9F\xE4\xB8\x80");
	lv_obj_set_style_text_font(foot, &lv_font_maple_20_bold, 0);
	lv_obj_set_style_text_color(foot, lv_color_hex(WISTERIA), 0);
	lv_obj_set_align(foot, LV_ALIGN_BOTTOM_MID);
	lv_obj_set_y(foot, -10);

	uint32_t gui_loop_cnt = 0;

	while (1)
	{
		vTaskDelay(pdMS_TO_TICKS(100));
		memset(show_buff, 0, sizeof(show_buff));
		snprintf((char *)show_buff, sizeof(show_buff), "%.1f\r\n", aht30.temperature);
		lv_label_set_text(temp_label, show_buff);
    	snprintf((char *)show_buff, sizeof(show_buff), "%.1f\r\n", aht30.humidity);
		lv_label_set_text(humi_label, show_buff);

		lv_obj_align_to(temp_unit, temp_label, LV_ALIGN_OUT_RIGHT_MID, 8, -1);
		lv_obj_align_to(humi_unit, humi_label, LV_ALIGN_OUT_RIGHT_MID, 8, -1);
		lv_timer_handler();

		/* Print LVGL heap usage every ~1s (10 loops * 100ms) */
		if (++gui_loop_cnt % 50 == 0)
		{
			lv_mem_monitor_t mon;
			lv_mem_monitor(&mon);
			printf("LVGL mem: total=%u free=%u used=%u%% frag=%u%% max_used=%u\r\n",
			       (unsigned)mon.total_size, (unsigned)mon.free_size,
			       mon.used_pct, mon.frag_pct, (unsigned)mon.max_used);
		}
	}
}

int main(void)
{
	debug_init(115200);
	printf("[SYS] Build Date: %s %s\n", __DATE__, __TIME__);
	Delay_Init();
	st7789_init();
	
	bool ret = aht30_init(&aht30, GPIOB, I2C2, GPIO_Pin_10, GPIO_Pin_11, GPIO_PinSource10, GPIO_PinSource11, GPIO_AF_I2C2, 100000ul);
	
	if (ret != true)
	{
		printf("[DEBUG] aht30 init failed!\r\n");
	}

	xTaskCreate((TaskFunction_t)Task_AHT30, 
				(const char*   )"Task_AHT30", 
				(uint32_t      )128,
				(void*         )NULL,
				(UBaseType_t   )6,
				(TaskHandle_t* )AHT30Task_Handler);

	xTaskCreate((TaskFunction_t )Task_GUI,              
                (const char*    )"Task_LCD",            
                (uint16_t       )1024,                  
                (void*          )NULL,                  
                (UBaseType_t    )5,                     
                (TaskHandle_t*  )&GUITask_Handler);     


	vTaskStartScheduler();
	
	while (1)
	{
		Delay_Ms(1000);
	}
}

void vAssertCalled(const char *file, int line)
{
	printf("Assert Called: %s(%d)\n", file, line);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	printf("Stack Overflowed: %s\n", pcTaskName);
	configASSERT(0);
}

void vApplicationMallocFailedHook(void)
{
	printf("Malloc Failed\n");
	configASSERT(0);
}
