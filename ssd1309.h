#ifndef _SSD1309_INCLUDED_
#define _SSD1309_INCLUDED_

#include <avr64dd32.h>

#ifndef SSD1309_USE_I2C
#define SSD1309_USE_I2C   0
#endif

#define SSD1309_I2C_ADDR  0x3C

#define OLED_I2C_SCL_PORT PORTA
#define OLED_I2C_SCL_bm   PIN2_bm
#define OLED_I2C_SCL_CTRL PORTA.PIN2CTRL
#define OLED_I2C_SDA_PORT PORTA
#define OLED_I2C_SDA_bm   PIN3_bm
#define OLED_I2C_SDA_CTRL PORTA.PIN3CTRL

#define OLED_SCK_PORT   PORTA
#define OLED_SCK_bm     PIN6_bm
#define OLED_MOSI_PORT  PORTA
#define OLED_MOSI_bm    PIN4_bm
#define OLED_SS_PORT    PORTA
#define OLED_SS_bm      PIN7_bm

#define OLED_CS_PORT    PORTD
#define OLED_CS_bm      PIN1_bm
#define OLED_DC_PORT    PORTD
#define OLED_DC_bm      PIN2_bm
#define OLED_RES_PORT   PORTC
#define OLED_RES_bm     PIN3_bm

extern unsigned char oled_fb[1024];

void ssd1309_init(void);
void ssd1309_cmd(unsigned char c);
void ssd1309_data(unsigned char d);
void ssd1309_flush(void);

void oled_clear(void);
void oled_px(unsigned char x, unsigned char y, unsigned char on);
void oled_hline(unsigned char x0, unsigned char x1, unsigned char y, unsigned char on);
void oled_vline(unsigned char y0, unsigned char y1, unsigned char x, unsigned char on);
void oled_line(int x0, int y0, int x1, int y1, unsigned char on);
void oled_rect(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char on);
void oled_fillrect(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char on);
void oled_circle(int cx, int cy, int r, unsigned char on);
void oled_bmp(unsigned char x0, unsigned char y0, unsigned char w, unsigned char h, flash unsigned char *img);

void oled_demo(void);

#endif
