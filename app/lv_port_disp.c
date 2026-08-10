#include "lv_port_disp.h"
#include "st7789.h"
#include "lvgl.h"
#include "src/drivers/display/st7789/lv_st7789.h"

#define DISP_BUF_LINES 20
static lv_color_t buf1[ST7789_WIDTH * DISP_BUF_LINES];
static lv_color_t buf2[ST7789_WIDTH * DISP_BUF_LINES];

static void st7789_send_cmd_cb(lv_display_t *disp, const uint8_t *cmd, size_t cmd_size,
                               const uint8_t *param, size_t param_size)
{
    st7789_write_cmd(cmd, cmd_size, param, param_size);
}

static void st7789_send_color_cb(lv_display_t *disp, const uint8_t *cmd, size_t cmd_size,
                                 uint8_t *param, size_t param_size)
{
    st7789_write_color(cmd, cmd_size, param, param_size);
    lv_display_flush_ready(disp);
}

void lv_port_disp_init(void)
{
    lv_display_t *disp = lv_st7789_create(ST7789_WIDTH, ST7789_HEIGHT, LV_LCD_FLAG_NONE,
                                          st7789_send_cmd_cb, st7789_send_color_cb);
    lv_st7789_set_invert(disp, false);
    lv_display_set_buffers(disp, buf1, buf2, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* 复位后 ST7789 GRAM 保留上一帧内容，先整屏刷黑一次 */
    st7789_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, BLACK);
}
