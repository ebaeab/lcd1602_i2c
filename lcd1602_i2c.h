#ifndef LCD1602_I2C_H
#define LCD1602_I2C_H

#include <stdint.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>

// PCF8574AT I2C address (A0=0, A1=0, A2=0)
#define PCF8574AT_ADDR 0x3F

// LCD commands
#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME 0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_CURSORSHIFT 0x10
#define LCD_FUNCTIONSET 0x20
#define LCD_SETCGRAMADDR 0x40
#define LCD_SETDDRAMADDR 0x80

// Flags for display entry mode
#define LCD_ENTRYRIGHT 0x00
#define LCD_ENTRYLEFT 0x02
#define LCD_ENTRYSHIFTINCREMENT 0x01
#define LCD_ENTRYSHIFTDECREMENT 0x00

// Flags for display on/off control
#define LCD_DISPLAYON 0x04
#define LCD_DISPLAYOFF 0x00
#define LCD_CURSORON 0x02
#define LCD_CURSOROFF 0x00
#define LCD_BLINKON 0x01
#define LCD_BLINKOFF 0x00

// Flags for display/cursor shift
#define LCD_DISPLAYMOVE 0x08
#define LCD_CURSORMOVE 0x00
#define LCD_MOVERIGHT 0x04
#define LCD_MOVELEFT 0x00

// Flags for function set
#define LCD_8BITMODE 0x10
#define LCD_4BITMODE 0x00
#define LCD_2LINE 0x08
#define LCD_1LINE 0x00
#define LCD_5x10DOTS 0x04
#define LCD_5x8DOTS 0x00

// PCF8574AT pin mapping
#define LCD_RS 0x01  // Register Select
#define LCD_RW 0x02  // Read/Write
#define LCD_EN 0x04  // Enable
#define LCD_BL 0x08  // Backlight
#define LCD_D4 0x10  // Data bit 4
#define LCD_D5 0x20  // Data bit 5
#define LCD_D6 0x40  // Data bit 6
#define LCD_D7 0x80  // Data bit 7

typedef struct {
    int i2c_fd;
    uint8_t addr;
    uint8_t backlight;
    uint8_t displaycontrol;
    uint8_t displaymode;
    uint8_t displayfunction;
} lcd1602_t;

// Function prototypes
int lcd1602_init(lcd1602_t *lcd, const char *i2c_device, uint8_t addr);
void lcd1602_close(lcd1602_t *lcd);
void lcd1602_clear(lcd1602_t *lcd);
void lcd1602_home(lcd1602_t *lcd);
void lcd1602_set_cursor(lcd1602_t *lcd, uint8_t col, uint8_t row);
void lcd1602_write_char(lcd1602_t *lcd, char c);
void lcd1602_write_string(lcd1602_t *lcd, const char *str);
void lcd1602_display_on(lcd1602_t *lcd);
void lcd1602_display_off(lcd1602_t *lcd);
void lcd1602_cursor_on(lcd1602_t *lcd);
void lcd1602_cursor_off(lcd1602_t *lcd);
void lcd1602_blink_on(lcd1602_t *lcd);
void lcd1602_blink_off(lcd1602_t *lcd);
void lcd1602_backlight_on(lcd1602_t *lcd);
void lcd1602_backlight_off(lcd1602_t *lcd);
void lcd1602_scroll_left(lcd1602_t *lcd);
void lcd1602_scroll_right(lcd1602_t *lcd);
void lcd1602_autoscroll_on(lcd1602_t *lcd);
void lcd1602_autoscroll_off(lcd1602_t *lcd);
void lcd1602_left_to_right(lcd1602_t *lcd);
void lcd1602_right_to_left(lcd1602_t *lcd);
void lcd1602_create_char(lcd1602_t *lcd, uint8_t location, uint8_t charmap[]);

#endif // LCD1602_I2C_H
