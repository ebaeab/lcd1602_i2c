#include "lcd1602_i2c.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

extern int get_wlan_ip_addr(char *ip_addr);
extern int wait_wlan_connect();

static lcd1602_t lcd;
static volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

void display_demo(lcd1602_t *lcd) {
    printf("LCD1602 I2C Demo Started\n");
    
    // Clear display
    lcd1602_clear(lcd);
    sleep(1);
    lcd1602_clear(lcd);
    // Display welcome message
    lcd1602_set_cursor(lcd, 0, 0);
    lcd1602_write_string(lcd, "Hello RK3308B!");
    lcd1602_set_cursor(lcd, 0, 1);
    lcd1602_write_string(lcd, "I2C LCD Demo");
    
    sleep(1);
    
    // Scroll text demo
    //lcd1602_clear(lcd);
    //lcd1602_set_cursor(lcd, 0, 0);
    //lcd1602_write_string(lcd, "Scrolling Text");
    
    //for (int i = 0; i < 16 && running; i++) {
    //    lcd1602_scroll_left(lcd);
    //    usleep(300000); // 300ms
   // }
    
    //sleep(1);
    
    // Cursor and blink demo
    //lcd1602_clear(lcd);
    //lcd1602_set_cursor(lcd, 0, 0);
    //lcd1602_write_string(lcd, "Cursor Demo");
    //lcd1602_set_cursor(lcd, 0, 1);
    //lcd1602_write_string(lcd, "Position: 0");
    
    //lcd1602_cursor_on(lcd);
    //lcd1602_blink_on(lcd);
    
   // for (int i = 1; i <= 10 && running; i++) {
   //     lcd1602_set_cursor(lcd, 10, 1);
   //     char pos_str[4];
   //     snprintf(pos_str, sizeof(pos_str), "%d", i);
    //    lcd1602_write_string(lcd, pos_str);
    //    sleep(1);
    //}
    
   // lcd1602_cursor_off(lcd);
   // lcd1602_blink_off(lcd);
    
   // sleep(1);
    
    // Custom character demo
    uint8_t heart[8] = {
        0b00000,
        0b01010,
        0b11111,
        0b11111,
        0b11111,
        0b01110,
        0b00100,
        0b00000
    };
    
    uint8_t smiley[8] = {
        0b00000,
        0b00000,
        0b01010,
        0b00000,
        0b00000,
        0b10001,
        0b01110,
        0b00000
    };
    
    lcd1602_create_char(lcd, 0, heart);
    lcd1602_create_char(lcd, 1, smiley);
    
    lcd1602_clear(lcd);
    lcd1602_set_cursor(lcd, 0, 0);
    lcd1602_write_string(lcd, "Custom Chars:");
    lcd1602_write_char(lcd, 0);
    lcd1602_write_char(lcd, ' ');
    lcd1602_write_char(lcd, 1);
    
    lcd1602_set_cursor(lcd, 0, 1);
    lcd1602_write_string(lcd, "Made with Love!");
    
    sleep(1);
    char ip_a[50] = {0};
    get_wlan_ip_addr(ip_a);
    lcd1602_clear(lcd);
    lcd1602_set_cursor(lcd, 0, 0);
    lcd1602_write_string(lcd, ip_a);

    // Real-time clock demo
    time_t t;
    struct tm *tm_info;
    char time_str[20];
    char date_str[20];
    
    while (running) {
        time(&t);
        tm_info = localtime(&t);
        
        strftime(time_str, sizeof(time_str), "Time: %H:%M:%S", tm_info);
        strftime(date_str, sizeof(date_str), "Date: %Y-%m-%d", tm_info);
        
        lcd1602_set_cursor(lcd, 0, 1);
        lcd1602_write_string(lcd, time_str);
        //lcd1602_set_cursor(lcd, 0, 1);
        //lcd1602_write_string(lcd, date_str);
        
        sleep(1);
    }
}

int main(int argc, char *argv[]) {
    const char *i2c_device = "/dev/i2c-1"; // Default I2C bus for RK3308B
    uint8_t i2c_addr = PCF8574AT_ADDR;
    
    // Parse command line arguments
    if (argc > 1) {
        i2c_device = argv[1];
    }
    if (argc > 2) {
        i2c_addr = (uint8_t)strtol(argv[2], NULL, 16);
    }
    
    printf("LCD1602 I2C Driver Demo\n");
    printf("I2C Device: %s\n", i2c_device);
    printf("I2C Address: 0x%02x\n", i2c_addr);
    
    // Initialize LCD
    if (lcd1602_init(&lcd, i2c_device, i2c_addr) != 0) {
        fprintf(stderr, "Failed to initialize LCD1602\n");
        return 1;
    }
    
    printf("LCD1602 initialized successfully!\n");
    
    wait_wlan_connect(); 

    // Set up signal handler for clean exit
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Run demo
    display_demo(&lcd);
    
    // Clean up
    lcd1602_clear(&lcd);
    lcd1602_display_off(&lcd);
    lcd1602_backlight_off(&lcd);
    lcd1602_close(&lcd);
    
    printf("\nLCD1602 Demo Finished\n");
    return 0;
}
