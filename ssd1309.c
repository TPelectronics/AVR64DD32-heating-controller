#include <avr64dd32.h>
#include <delay.h>
#include "ssd1309.h"

unsigned char oled_fb[1024];

static flash unsigned char oled_logo[32] = {
    0x80,0x01, 0x40,0x02, 0x20,0x04, 0x10,0x08,
    0x08,0x10, 0x04,0x20, 0x02,0x40, 0x01,0x80,
    0x01,0x80, 0x02,0x40, 0x04,0x20, 0x08,0x10,
    0x10,0x08, 0x20,0x04, 0x40,0x02, 0x80,0x01
};

static void oled_spi_xfer(unsigned char b)
{
    SPI0.DATA = b;
    while ((SPI0.INTFLAGS & SPI_IF_bm) == 0) { }
}

void ssd1309_cmd(unsigned char c)
{
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTCLR = OLED_DC_bm;
    oled_spi_xfer(c);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

void ssd1309_data(unsigned char d)
{
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTSET = OLED_DC_bm;
    oled_spi_xfer(d);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

void ssd1309_init(void)
{
    PORTMUX.SPIROUTEA = 0x00;
    OLED_SCK_PORT.DIRSET = OLED_SCK_bm;
    OLED_MOSI_PORT.DIRSET = OLED_MOSI_bm;
    OLED_SS_PORT.DIRSET = OLED_SS_bm;
    OLED_SS_PORT.OUTSET = OLED_SS_bm;
    OLED_CS_PORT.DIRSET = OLED_CS_bm;
    OLED_DC_PORT.DIRSET = OLED_DC_bm;
    OLED_RES_PORT.DIRSET = OLED_RES_bm;
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
    OLED_DC_PORT.OUTSET = OLED_DC_bm;
    OLED_RES_PORT.OUTSET = OLED_RES_bm;
    SPI0.CTRLB = SPI_SSD_bm;
    SPI0.CTRLA = SPI_ENABLE_bm | SPI_MASTER_bm | SPI_PRESC_DIV4_gc | SPI_MODE_0_gc;
    OLED_RES_PORT.OUTCLR = OLED_RES_bm;
    delay_ms(20);
    OLED_RES_PORT.OUTSET = OLED_RES_bm;
    delay_ms(20);
    ssd1309_cmd(0xFD); ssd1309_cmd(0x12);
    ssd1309_cmd(0xAE);
    ssd1309_cmd(0xD5); ssd1309_cmd(0x80);
    ssd1309_cmd(0xA8); ssd1309_cmd(0x3F);
    ssd1309_cmd(0xD3); ssd1309_cmd(0x00);
    ssd1309_cmd(0x40);
    ssd1309_cmd(0x8D); ssd1309_cmd(0x14);
    ssd1309_cmd(0x20); ssd1309_cmd(0x02);
    ssd1309_cmd(0xA1);
    ssd1309_cmd(0xC8);
    ssd1309_cmd(0xDA); ssd1309_cmd(0x12);
    ssd1309_cmd(0x81); ssd1309_cmd(0xCF);
    ssd1309_cmd(0xD9); ssd1309_cmd(0xF1);
    ssd1309_cmd(0xDB); ssd1309_cmd(0x40);
    ssd1309_cmd(0xA4);
    ssd1309_cmd(0xA6);
    ssd1309_cmd(0xAF);
    delay_ms(100);
    oled_clear();
    ssd1309_flush();
}

void ssd1309_flush(void)
{
    unsigned char p, i;
    for (p = 0; p < 8; p++)
    {
        ssd1309_cmd(0xB0 | p);
        ssd1309_cmd(0x00);
        ssd1309_cmd(0x10);
        OLED_CS_PORT.OUTCLR = OLED_CS_bm;
        OLED_DC_PORT.OUTSET = OLED_DC_bm;
        for (i = 0; i < 128; i++) oled_spi_xfer(oled_fb[p*128 + i]);
        OLED_CS_PORT.OUTSET = OLED_CS_bm;
    }
}

void oled_clear(void)
{
    unsigned int i;
    for (i = 0; i < 1024; i++) oled_fb[i] = 0x00;
}

void oled_px(unsigned char x, unsigned char y, unsigned char on)
{
    if (x > 127 || y > 63) return;
    if (on) oled_fb[(y>>3)*128 + x] |= (1<<(y&7));
    else    oled_fb[(y>>3)*128 + x] &= ~(1<<(y&7));
}

void oled_hline(unsigned char x0, unsigned char x1, unsigned char y, unsigned char on)
{
    unsigned char x;
    if (y > 63) return;
    for (x = x0; x <= x1; x++) oled_px(x, y, on);
}

void oled_vline(unsigned char y0, unsigned char y1, unsigned char x, unsigned char on)
{
    unsigned char y;
    if (x > 127) return;
    for (y = y0; y <= y1; y++) oled_px(x, y, on);
}

void oled_line(int x0, int y0, int x1, int y1, unsigned char on)
{
    int dx, dy, sx, sy, ax, ay, err, e2, x, y;
    dx = x1 - x0;
    dy = y1 - y0;
    sx = (dx >= 0) ? 1 : -1;
    sy = (dy >= 0) ? 1 : -1;
    ax = (dx >= 0) ? dx : -dx;
    ay = (dy >= 0) ? dy : -dy;
    err = ax - ay;
    x = x0;
    y = y0;
    while (1)
    {
        oled_px((unsigned char)x, (unsigned char)y, on);
        if (x == x1 && y == y1) break;
        e2 = 2*err;
        if (e2 > -ay) { err -= ay; x += sx; }
        if (e2 <  ax) { err += ax; y += sy; }
    }
}

void oled_rect(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char on)
{
    oled_hline(x0, x1, y0, on);
    oled_hline(x0, x1, y1, on);
    oled_vline(y0, y1, x0, on);
    oled_vline(y0, y1, x1, on);
}

void oled_fillrect(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char on)
{
    unsigned char y;
    for (y = y0; y <= y1; y++) oled_hline(x0, x1, y, on);
}

void oled_circle(int cx, int cy, int r, unsigned char on)
{
    int x, y, err;
    x = r;
    y = 0;
    err = 1 - r;
    while (x >= y)
    {
        oled_px((unsigned char)(cx+x), (unsigned char)(cy+y), on);
        oled_px((unsigned char)(cx-x), (unsigned char)(cy+y), on);
        oled_px((unsigned char)(cx+x), (unsigned char)(cy-y), on);
        oled_px((unsigned char)(cx-x), (unsigned char)(cy-y), on);
        oled_px((unsigned char)(cx+y), (unsigned char)(cy+x), on);
        oled_px((unsigned char)(cx-y), (unsigned char)(cy+x), on);
        oled_px((unsigned char)(cx+y), (unsigned char)(cy-x), on);
        oled_px((unsigned char)(cx-y), (unsigned char)(cy-x), on);
        y++;
        if (err < 0) err += 2*y + 1;
        else { x--; err += 2*(y - x) + 1; }
    }
}

void oled_bmp(unsigned char x0, unsigned char y0, unsigned char w, unsigned char h, flash unsigned char *img)
{
    unsigned char x, y;
    unsigned int n;
    n = 0;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
        {
            if (img[n>>3] & (0x80>>(n&7))) oled_px(x0+x, y0+y, 1);
            n++;
        }
}

void oled_demo(void)
{
    oled_clear();
    oled_rect(0, 0, 127, 63, 1);
    oled_fillrect(4, 4, 44, 22, 1);
    oled_circle(92, 32, 22, 1);
    oled_line(0, 63, 127, 40, 1);
    oled_bmp(56, 24, 16, 16, oled_logo);
    ssd1309_flush();
}
