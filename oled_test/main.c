#include <avr64dd32.h>
#include <delay.h>
#include "../ssd1309.h"

void main(void)
{
    unsigned char x = 4;
    ssd1309_init();
    oled_demo();
    delay_ms(1500);
    while (1)
    {
        oled_clear();
        oled_rect(0, 0, 127, 63, 1);
        oled_circle(64, 32, 12, 1);
        oled_fillrect(x, 28, x + 8, 36, 1);
        ssd1309_flush();
        x += 4;
        if (x > 112) x = 4;
        delay_ms(40);
    }
}
