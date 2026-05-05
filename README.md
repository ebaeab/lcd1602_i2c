# LCD1602 I2C Driver for RK3308B

基于RK3308B平台的用户空间I2C驱动，通过PCF8574AT扩展器控制LCD1602A液晶显示器。

## 硬件连接

### PCF8574AT引脚连接
- P0 (D0) → LCD D4
- P1 (D1) → LCD D5  
- P2 (D2) → LCD D6
- P3 (D3) → LCD D7
- P4 (D4) → LCD RS
- P5 (D5) → LCD RW (接地)
- P6 (D6) → LCD EN
- P7 (D7) → LCD Backlight

### I2C地址
- PCF8574AT默认地址: 0x27 (A0=0, A1=0, A2=0)
- 如果使用PCF8574T，地址为0x3F

## 编译和运行

### 依赖安装
```bash
sudo apt update
sudo apt install build-essential libi2c-dev
```

### 编译驱动
```bash
cd lcd1602_i2c
make
```

### I2C设备权限
确保用户有访问I2C设备的权限：
```bash
sudo usermod -a -G i2c $USER
# 重新登录生效
```

### 测试I2C连接
```bash
# 编译测试程序
gcc -o test_i2c test_i2c.c
# 测试连接
./test_i2c /dev/i2c-0 0x27
```

### 运行演示程序
```bash
./lcd1602_demo
```

带参数运行（指定I2C设备和地址）：
```bash
./lcd1602_demo /dev/i2c-1 0x3F
```

## API函数说明

### 基本操作
- `lcd1602_init()` - 初始化LCD
- `lcd1602_close()` - 关闭LCD
- `lcd1602_clear()` - 清屏
- `lcd1602_home()` - 光标归位

### 显示控制
- `lcd1602_set_cursor()` - 设置光标位置
- `lcd1602_write_char()` - 写入单个字符
- `lcd1602_write_string()` - 写入字符串

### 功能控制
- `lcd1602_display_on/off()` - 显示开关
- `lcd1602_cursor_on/off()` - 光标开关
- `lcd1602_blink_on/off()` - 闪烁开关
- `lcd1602_backlight_on/off()` - 背光控制

### 高级功能
- `lcd1602_scroll_left/right()` - 滚动显示
- `lcd1602_autoscroll_on/off()` - 自动滚动
- `lcd1602_create_char()` - 创建自定义字符

## RK3308B特定配置

### I2C总线
RK3308B通常使用：
- `/dev/i2c-0` - 主I2C总线
- `/dev/i2c-1` - 辅助I2C总线

### 设备树配置（如果需要）
在设备树中添加I2C设备节点：
```dts
&i2c0 {
    status = "okay";
    
    pcf8574: pcf8574@27 {
        compatible = "nxp,pcf8574";
        reg = <0x27>;
        gpio-controller;
        #gpio-cells = <2>;
    };
};
```

## 故障排除

### 常见问题
1. **权限错误**: 确保用户属于i2c组
2. **设备不存在**: 检查I2C总线号是否正确
3. **地址错误**: 使用i2cdetect扫描I2C设备
4. **接线错误**: 确认PCF8574AT引脚连接正确

### 调试命令
```bash
# 扫描I2C设备
i2cdetect -y 0
# 查看I2C设备列表
ls -l /dev/i2c*
# 检查内核消息
dmesg | grep i2c
```

## 示例代码

```c
#include "lcd1602_i2c.h"

int main() {
    lcd1602_t lcd;
    
    // 初始化LCD
    if (lcd1602_init(&lcd, "/dev/i2c-0", 0x27) == 0) {
        // 显示文本
        lcd1602_set_cursor(&lcd, 0, 0);
        lcd1602_write_string(&lcd, "Hello RK3308B!");
        lcd1602_set_cursor(&lcd, 0, 1);
        lcd1602_write_string(&lcd, "I2C LCD Demo");
        
        sleep(5);
        
        // 清理
        lcd1602_close(&lcd);
    }
    
    return 0;
}
```

## 参考资料

- [LCD1602_I2C_Linux](https://github.com/MikhailBerezhanov/LCD1602_I2C_Linux)

## 许可证

MIT License