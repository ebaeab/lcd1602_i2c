#include "lcd1602_i2c.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

// Private function prototypes
static int lcd1602_write_4bits(lcd1602_t *lcd, uint8_t value);
static int lcd1602_pulse_enable(lcd1602_t *lcd, uint8_t data);
static int lcd1602_write_i2c(lcd1602_t *lcd, uint8_t data);
static int lcd1602_command(lcd1602_t *lcd, uint8_t command);
static int lcd1602_8bit_write(lcd1602_t *lcd, uint8_t data);

int lcd1602_init(lcd1602_t *lcd, const char *i2c_device, uint8_t addr) {
    if (!lcd || !i2c_device) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return -1;
    }

    // Open I2C bus
    lcd->i2c_fd = open(i2c_device, O_RDWR);
    if (lcd->i2c_fd < 0) {
        fprintf(stderr, "Failed to open I2C device %s: %s\n", i2c_device, strerror(errno));
        return -1;
    }

    // Set I2C slave address
    if (ioctl(lcd->i2c_fd, I2C_SLAVE, addr) < 0) {
        fprintf(stderr, "Failed to set I2C slave address 0x%02x: %s\n", addr, strerror(errno));
        close(lcd->i2c_fd);
        return -1;
    }

    lcd->addr = addr;
    lcd->backlight = LCD_BL;
    lcd->displayfunction = LCD_4BITMODE | LCD_2LINE | LCD_5x8DOTS;
    lcd->displaycontrol = LCD_DISPLAYON | LCD_CURSOROFF | LCD_BLINKOFF;
    lcd->displaymode = LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT;

    // Wait for LCD to power up
    usleep(50000); // 50ms
    
    // Initialize LCD in 4-bit mode
    if (lcd1602_8bit_write(lcd, 0x30) < 0) return -1;
    usleep(4500); // 4.5ms
    if (lcd1602_8bit_write(lcd, 0x30) < 0) return -1;
    usleep(4500); // 4.5ms
    if (lcd1602_8bit_write(lcd, 0x30) < 0) return -1;
    usleep(150);  // 150μs
    if (lcd1602_8bit_write(lcd, 0x20) < 0) return -1;
    
    // Set 4-bit interface, 2 lines, 5x8 font
    if (lcd1602_command(lcd, LCD_FUNCTIONSET | lcd->displayfunction) < 0) return -1;
    
    // Turn display on with no cursor or blinking
    if (lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol) < 0) return -1;
    
    // Clear display
    if (lcd1602_command(lcd, LCD_CLEARDISPLAY) < 0) return -1;
    usleep(2000); // 2ms
    
    // Set entry mode
    if (lcd1602_command(lcd, LCD_ENTRYMODESET | lcd->displaymode) < 0) return -1;
    
    return 0;
}

void lcd1602_close(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    if (lcd->i2c_fd >= 0) {
        close(lcd->i2c_fd);
        lcd->i2c_fd = -1;
    }
}

void lcd1602_clear(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd1602_command(lcd, LCD_CLEARDISPLAY);
    usleep(2000); // 2ms
}

void lcd1602_home(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd1602_command(lcd, LCD_RETURNHOME);
    usleep(2000); // 2ms
}

void lcd1602_set_cursor(lcd1602_t *lcd, uint8_t col, uint8_t row) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};
    if (row > 1) {
        row = 1; // LCD1602 only has 2 rows
    }
    if (col > 15) {
        col = 15; // LCD1602 only has 16 columns
    }
    lcd1602_command(lcd, LCD_SETDDRAMADDR | (col + row_offsets[row]));
}

void lcd1602_write_char(lcd1602_t *lcd, char c) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    uint8_t data = c;
    uint8_t high = data & 0xF0;
    uint8_t low = (data << 4) & 0xF0;
    
    // Send high nibble
    lcd1602_write_4bits(lcd, high | LCD_RS);
    
    // Send low nibble
    lcd1602_write_4bits(lcd, low | LCD_RS);
}

void lcd1602_write_string(lcd1602_t *lcd, const char *str) {
    if (!lcd || !str) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    while (*str && strlen(str) < 32) { // Prevent excessive writing
        lcd1602_write_char(lcd, *str++);
    }
}

void lcd1602_display_on(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol |= LCD_DISPLAYON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_display_off(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol &= ~LCD_DISPLAYON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_cursor_on(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol |= LCD_CURSORON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_cursor_off(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol &= ~LCD_CURSORON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_blink_on(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol |= LCD_BLINKON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_blink_off(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaycontrol &= ~LCD_BLINKON;
    lcd1602_command(lcd, LCD_DISPLAYCONTROL | lcd->displaycontrol);
}

void lcd1602_backlight_on(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->backlight = LCD_BL;
    lcd1602_write_i2c(lcd, 0);
}

void lcd1602_backlight_off(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->backlight = 0;
    lcd1602_write_i2c(lcd, 0);
}

void lcd1602_scroll_left(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd1602_command(lcd, LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVELEFT);
}

void lcd1602_scroll_right(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd1602_command(lcd, LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVERIGHT);
}

void lcd1602_autoscroll_on(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaymode |= LCD_ENTRYSHIFTINCREMENT;
    lcd1602_command(lcd, LCD_ENTRYMODESET | lcd->displaymode);
}

void lcd1602_autoscroll_off(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaymode &= ~LCD_ENTRYSHIFTINCREMENT;
    lcd1602_command(lcd, LCD_ENTRYMODESET | lcd->displaymode);
}

void lcd1602_left_to_right(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaymode |= LCD_ENTRYLEFT;
    lcd1602_command(lcd, LCD_ENTRYMODESET | lcd->displaymode);
}

void lcd1602_right_to_left(lcd1602_t *lcd) {
    if (!lcd) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    lcd->displaymode &= ~LCD_ENTRYLEFT;
    lcd1602_command(lcd, LCD_ENTRYMODESET | lcd->displaymode);
}

void lcd1602_create_char(lcd1602_t *lcd, uint8_t location, uint8_t charmap[]) {
    if (!lcd || !charmap) {
        fprintf(stderr, "Error: NULL pointer detected\n");
        return;
    }

    location &= 0x7; // Only 8 locations (0-7)
    lcd1602_command(lcd, LCD_SETCGRAMADDR | (location << 3));
    for (int i = 0; i < 8; i++) {
        lcd1602_write_char(lcd, charmap[i]);
    }
}

// Private functions
static int lcd1602_write_4bits(lcd1602_t *lcd, uint8_t value) {
    if (!lcd) {
        return -1;
    }
    return lcd1602_pulse_enable(lcd, value);
}

static int lcd1602_pulse_enable(lcd1602_t *lcd, uint8_t data) {
    if (!lcd) {
        return -1;
    }

    if (lcd1602_write_i2c(lcd, data | lcd->backlight | LCD_EN) < 0) return -1; // Enable high
    usleep(10);
    if (lcd1602_write_i2c(lcd, data | lcd->backlight) < 0) return -1; // Enable low
    usleep(50); // 50μs
    return 0;
}

static int lcd1602_8bit_write(lcd1602_t *lcd, uint8_t data) {
    if (!lcd) {
        return -1;
    }

    if (lcd1602_write_i2c(lcd, data) < 0) return -1; // Enable high
    usleep(10);
    if (lcd1602_write_i2c(lcd, data | LCD_EN) < 0) return -1; // Enable high
    usleep(10);
    if (lcd1602_write_i2c(lcd, data & ~LCD_EN) < 0) return -1; // Enable low
    usleep(50); // 50μs
    return 0;
}

static int lcd1602_write_i2c(lcd1602_t *lcd, uint8_t data) {
    if (!lcd || lcd->i2c_fd < 0) {
        return -1;
    }

    if (write(lcd->i2c_fd, &data, 1) != 1) {
        fprintf(stderr, "Failed to write to I2C device: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

static int lcd1602_command(lcd1602_t *lcd, uint8_t command) {
    if (!lcd) {
        return -1;
    }

    uint8_t high = command & 0xF0;
    uint8_t low = (command << 4) & 0xF0;
    
    // Send high nibble
    if (lcd1602_write_4bits(lcd, high) < 0) return -1;
    
    // Send low nibble
    if (lcd1602_write_4bits(lcd, low) < 0) return -1;
    
    return 0;
}
