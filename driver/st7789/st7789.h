#ifndef __ST7789_H__
#define __ST7789_H__

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "font.h"
#include "image.h"

#define ST7789_WIDTH    240
#define ST7789_HEIGHT   320

//画笔颜色
#define WHITE              0xFFFF
#define BLACK              0x0000      
#define BLUE               0x001F  
#define BRED               0XF81F
#define GRED               0XFFE0
#define GBLUE              0X07FF
#define RED                0xF800
#define MAGENTA            0xF81F
#define GREEN              0x07E0
#define CYAN               0x7FFF
#define YELLOW             0xFFE0
#define BROWN              0XBC40 //棕色
#define BRRED              0XFC07 //棕红色
#define GRAY               0X8430 //灰色
//GUI颜色

#define DARKBLUE           0X01CF    //深蓝色
#define LIGHTBLUE          0X7D7C    //浅蓝色  
#define GRAYBLUE           0X5458 //灰蓝色
//以上三色为PANEL的颜色 
 
#define LIGHTGREEN         0X841F //浅绿色
#define LIGHTGRAY          0xBDF7 //浅灰色(PANNEL)
#define LGRAY              0XC618 //浅灰色(PANNEL),窗体背景色

#define LGRAYBLUE          0XA651 //浅灰蓝色(中间层颜色)
#define LBBLUE             0X2B12 //浅棕蓝色(选择条目的反色)

#define SKYAZURE           0x4FC3F7 // 天空蔚蓝
#define PEWTER             0x9E9E9E // 银器灰
#define CORAL              0xFF8A65 // 珊瑚红
#define SAGE               0x81C784 // 暖色绿
#define WISTERIA           0xCE93D8 // 粉紫粉

#define mkcolor(r, g, b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))

typedef struct
{
    uint16_t width;
    uint16_t height;
    uint8_t  dir; // 0: vertical, 1: horizontal
    uint16_t setxcmd;  // Column address set command 0x2A
    uint16_t setycmd;  // Row address set command 0x2B
    uint16_t wramcmd;  // write g RAM command 0x2C

    uint16_t point_color;
    uint16_t back_color;
} st7789_dev_t;

extern st7789_dev_t st7789dev;

void st7789_init(void);
void st7789_fill_color(uint16_t xSta, uint16_t ySta, uint16_t xEnd, uint16_t yEnd, uint16_t color);
void st7789_write_string(int16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, const font_t *font);
void st7789_draw_image(uint16_t x, uint16_t y, const image_t *image);
void st7789_flush_area(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                       uint8_t *data, uint32_t len_bytes);


/* LVGL display driver callbacks - low level SPI access */
void st7789_write_cmd(const uint8_t *cmd, size_t cmd_size, const uint8_t *param, size_t param_size);
void st7789_write_color(const uint8_t *cmd, size_t cmd_size, uint8_t *data, size_t data_size);

#endif /* __ST7789_H__ */
