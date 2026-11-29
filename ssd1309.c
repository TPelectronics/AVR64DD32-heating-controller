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

static flash unsigned char oled_init_seq[] = {
    0xFD,0x12,
    0xAE,
    0xD5,0x80,
    0xA8,0x3F,
    0xD3,0x00,
    0x40,
    0x8D,0x14,
    0x20,0x02,
    0xA1,
    0xC8,
    0xDA,0x12,
    0x81,0xCF,
    0xD9,0xF1,
    0xDB,0x40,
    0xA4,
    0xA6,
    0xAF
};

#if SSD1309_USE_I2C

static void i2c_dly(void)
{
    delay_us(5);
}

static void i2c_scl_hi(void)
{
    OLED_I2C_SCL_PORT.DIRCLR = OLED_I2C_SCL_bm;
}

static void i2c_scl_lo(void)
{
    OLED_I2C_SCL_PORT.DIRSET = OLED_I2C_SCL_bm;
    OLED_I2C_SCL_PORT.OUTCLR = OLED_I2C_SCL_bm;
}

static void i2c_sda_hi(void)
{
    OLED_I2C_SDA_PORT.DIRCLR = OLED_I2C_SDA_bm;
}

static void i2c_sda_lo(void)
{
    OLED_I2C_SDA_PORT.DIRSET = OLED_I2C_SDA_bm;
    OLED_I2C_SDA_PORT.OUTCLR = OLED_I2C_SDA_bm;
}

static void i2c_start(void)
{
    i2c_sda_hi();
    i2c_scl_hi();
    i2c_dly();
    i2c_sda_lo();
    i2c_dly();
    i2c_scl_lo();
    i2c_dly();
}

static void i2c_stop(void)
{
    i2c_sda_lo();
    i2c_dly();
    i2c_scl_hi();
    i2c_dly();
    i2c_sda_hi();
    i2c_dly();
}

static void i2c_write(unsigned char b)
{
    unsigned char i;
    for (i = 0; i < 8; i++)
    {
        if (b & 0x80) i2c_sda_hi();
        else          i2c_sda_lo();
        b <<= 1;
        i2c_dly();
        i2c_scl_hi();
        i2c_dly();
        i2c_scl_lo();
        i2c_dly();
    }
    i2c_sda_hi();
    i2c_scl_hi();
    i2c_dly();
    i2c_scl_lo();
    i2c_dly();
}

static void oled_hw_init(void)
{
    OLED_I2C_SCL_CTRL = PORT_PULLUPEN_bm;
    OLED_I2C_SDA_CTRL = PORT_PULLUPEN_bm;
    i2c_sda_hi();
    i2c_scl_hi();
    delay_ms(10);
}

static void oled_reset(void)
{
    delay_ms(50);
}

static void oled_write_cmd(unsigned char c)
{
    i2c_start();
    i2c_write(SSD1309_I2C_ADDR << 1);
    i2c_write(0x00);
    i2c_write(c);
    i2c_stop();
}

static void oled_write_cmd_block(flash unsigned char *p, unsigned char n)
{
    unsigned char i;
    i2c_start();
    i2c_write(SSD1309_I2C_ADDR << 1);
    i2c_write(0x80);
    for (i = 0; i < n; i++) i2c_write(p[i]);
    i2c_stop();
}

static void oled_write_data(unsigned char d)
{
    i2c_start();
    i2c_write(SSD1309_I2C_ADDR << 1);
    i2c_write(0x40);
    i2c_write(d);
    i2c_stop();
}

static void oled_write_data_block(unsigned char *p, unsigned int n)
{
    unsigned int i;
    i2c_start();
    i2c_write(SSD1309_I2C_ADDR << 1);
    i2c_write(0xC0);
    for (i = 0; i < n; i++) i2c_write(p[i]);
    i2c_stop();
}

#else

static void oled_spi_xfer(unsigned char b)
{
    SPI0.DATA = b;
    while ((SPI0.INTFLAGS & SPI_IF_bm) == 0) { }
}

static void oled_hw_init(void)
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
}

static void oled_reset(void)
{
    OLED_RES_PORT.OUTCLR = OLED_RES_bm;
    delay_ms(20);
    OLED_RES_PORT.OUTSET = OLED_RES_bm;
    delay_ms(20);
}

static void oled_write_cmd(unsigned char c)
{
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTCLR = OLED_DC_bm;
    oled_spi_xfer(c);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

static void oled_write_cmd_block(flash unsigned char *p, unsigned char n)
{
    unsigned char i;
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTCLR = OLED_DC_bm;
    for (i = 0; i < n; i++) oled_spi_xfer(p[i]);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

static void oled_write_data(unsigned char d)
{
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTSET = OLED_DC_bm;
    oled_spi_xfer(d);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

static void oled_write_data_block(unsigned char *p, unsigned int n)
{
    unsigned int i;
    OLED_CS_PORT.OUTCLR = OLED_CS_bm;
    OLED_DC_PORT.OUTSET = OLED_DC_bm;
    for (i = 0; i < n; i++) oled_spi_xfer(p[i]);
    OLED_CS_PORT.OUTSET = OLED_CS_bm;
}

#endif

void ssd1309_cmd(unsigned char c)
{
    oled_write_cmd(c);
}

void ssd1309_data(unsigned char d)
{
    oled_write_data(d);
}

void ssd1309_init(void)
{
    oled_hw_init();
    oled_reset();
    oled_write_cmd_block(oled_init_seq, (unsigned char)sizeof(oled_init_seq));
    delay_ms(100);
    oled_clear();
    ssd1309_flush();
}

void ssd1309_flush(void)
{
    unsigned char p;
    for (p = 0; p < 8; p++)
    {
        oled_write_cmd(0xB0 | p);
        oled_write_cmd(0x00);
        oled_write_cmd(0x10);
        oled_write_data_block(&oled_fb[p*128], 128);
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
