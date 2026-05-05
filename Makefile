# Makefile for LCD1602 I2C driver
CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -li2c

TARGET = lcd1602_demo
TEST_TARGET = test_i2c
OBJS = wlan0_ip_monitor.o ipaddress.o lcd1602_i2c.o main.o
TEST_OBJS = test_i2c.o

all: $(TARGET) $(TEST_TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(TEST_OBJS) -o $(TEST_TARGET) $(LDFLAGS)

lcd1602_i2c.o: lcd1602_i2c.c lcd1602_i2c.h
	$(CC) $(CFLAGS) -c lcd1602_i2c.c

ipaddress.o: ipaddress.c
	$(CC) $(CFLAGS) -c ipaddress.c

wlan0_ip_monitor.o: wlan0_ip_monitor.c
	$(CC) $(CFLAGS) -c wlan0_ip_monitor.c

main.o: main.c lcd1602_i2c.h
	$(CC) $(CFLAGS) -c main.c

test_i2c.o: test_i2c.c
	$(CC) $(CFLAGS) -c test_i2c.c

clean:
	rm -f $(OBJS) $(TEST_OBJS) $(TARGET) $(TEST_TARGET)

install: $(TARGET)
	sudo cp $(TARGET) /usr/local/bin/
	sudo cp $(TEST_TARGET) /usr/local/bin/

.PHONY: all clean install
