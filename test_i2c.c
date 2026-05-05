#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <string.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    const char *i2c_device = "/dev/i2c-1";
    uint8_t addr = 0x3F; // PCF8574AT default address
    
    if (argc > 1) {
        i2c_device = argv[1];
    }
    if (argc > 2) {
        char *endptr;
        long val = strtol(argv[2], &endptr, 16);
        if (*endptr == '\0' && val >= 0 && val <= 0x7F) {
            addr = (uint8_t)val;
        } else {
            fprintf(stderr, "Error: Invalid I2C address. Must be a hex value between 0x00 and 0x7F\n");
            return 1;
        }
    }
    
    printf("Testing I2C connection on %s at address 0x%02x\n", i2c_device, addr);
    
    int fd = open(i2c_device, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Failed to open I2C device %s: %s\n", i2c_device, strerror(errno));
        fprintf(stderr, "Hint: Check if the device exists and you have proper permissions\n");
        return 1;
    }
    
    if (ioctl(fd, I2C_SLAVE, addr) < 0) {
        fprintf(stderr, "Failed to set I2C slave address 0x%02x: %s\n", addr, strerror(errno));
        fprintf(stderr, "Hint: Check if the device is connected and address is correct\n");
        close(fd);
        return 1;
    }
    
    // Try to write a byte to test connection
    uint8_t test_byte = 0x00;
    if (write(fd, &test_byte, 1) == 1) {
        printf("✓ I2C connection successful!\n");
        printf("  Device: %s\n", i2c_device);
        printf("  Address: 0x%02x\n", addr);
        printf("  PCF8574AT is responding correctly\n");
    } else {
        fprintf(stderr, "✗ I2C write failed: %s\n", strerror(errno));
        fprintf(stderr, "  Check if device exists and address is correct\n");
        fprintf(stderr, "  Try scanning with: i2cdetect -y <bus_number>\n");
        close(fd);
        return 1;
    }
    
    close(fd);
    return 0;
}
