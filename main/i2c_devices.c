#include <stdio.h>
#include "driver/i2c_master.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_devices.h"

// i2c pins (mpu and lcd share these)
#define sda_pin 38
#define scl_pin 37

// addresses
#define mpu_addr 0x68
#define lcd_addr 0x27   // if the lcd stays blank change this to what the scan prints (usually 0x3F)

// these let us talk to the bus and each device
i2c_master_bus_handle_t i2c_bus;
i2c_master_dev_handle_t mpu_dev;
i2c_master_dev_handle_t lcd_dev;


// ---------- bus ----------

void i2c_start(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda_pin,
        .scl_io_num = scl_pin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_new_master_bus(&bus_cfg, &i2c_bus);

    // add the mpu to the bus
    i2c_device_config_t mpu_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = mpu_addr,
        .scl_speed_hz = 100000,
    };
    i2c_master_bus_add_device(i2c_bus, &mpu_cfg, &mpu_dev);

    // add the lcd to the bus
    i2c_device_config_t lcd_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = lcd_addr,
        .scl_speed_hz = 100000,
    };
    i2c_master_bus_add_device(i2c_bus, &lcd_cfg, &lcd_dev);
}

// tries every address and prints the ones that answer
// should find 0x27 (lcd) and 0x68 (mpu)
void i2c_scan(void)
{
    printf("scanning i2c...\n");
    for (int addr = 0x08; addr < 0x78; addr++) {
        if (i2c_master_probe(i2c_bus, addr, 50) == ESP_OK) {
            printf("found device at 0x%02X\n", addr);
        }
    }
}


// ---------- mpu6050 ----------

void mpu_start(void)
{
    // the mpu is asleep when it turns on
    // writing 0 to register 0x6B wakes it up
    uint8_t wake[2] = {0x6B, 0x00};
    i2c_master_transmit(mpu_dev, wake, 2, 100);
    vTaskDelay(pdMS_TO_TICKS(100));
}

int mpu_read(mpu_data *d)
{
    uint8_t reg = 0x3B;   // first data register
    uint8_t raw[14];      // 6 bytes accel + 2 temp + 6 gyro

    // ask for register 0x3B and read 14 bytes in a row
    if (i2c_master_transmit_receive(mpu_dev, &reg, 1, raw, 14, 100) != ESP_OK) {
        return 0;
    }

    // every value is 2 bytes (high byte first) so stick them together
    int16_t ax = (raw[0] << 8) | raw[1];
    int16_t ay = (raw[2] << 8) | raw[3];
    int16_t az = (raw[4] << 8) | raw[5];
    int16_t t  = (raw[6] << 8) | raw[7];
    int16_t gx = (raw[8] << 8) | raw[9];
    int16_t gy = (raw[10] << 8) | raw[11];
    int16_t gz = (raw[12] << 8) | raw[13];

    // change raw numbers into real units
    d->ax = ax / 16384.0;   // 16384 = 1g
    d->ay = ay / 16384.0;
    d->az = az / 16384.0;
    d->gx = gx / 131.0;     // 131 = 1 deg per second
    d->gy = gy / 131.0;
    d->gz = gz / 131.0;
    d->temp = t / 340.0 + 36.53;   // formula from the datasheet

    return 1;
}


// ---------- lcd ----------

// backpack pins: p0 = rs   p2 = enable   p3 = backlight   p4-p7 = data
#define lcd_rs 0x01
#define lcd_en 0x04
#define lcd_light 0x08

// sends half a byte (4 bits) and pulses enable so the lcd reads it
void lcd_send4(uint8_t bits, uint8_t rs)
{
    uint8_t b = (bits & 0xF0) | rs | lcd_light;

    b = b | lcd_en;    // enable on
    i2c_master_transmit(lcd_dev, &b, 1, 100);
    esp_rom_delay_us(1);

    b = b & ~lcd_en;   // enable off
    i2c_master_transmit(lcd_dev, &b, 1, 100);
    esp_rom_delay_us(50);
}

// sends a full byte in 2 halves (the lcd is in 4 bit mode)
// rs = 0 for a command   rs = lcd_rs for a letter
void lcd_send(uint8_t val, uint8_t rs)
{
    lcd_send4(val, rs);        // top 4 bits
    lcd_send4(val << 4, rs);   // bottom 4 bits
}

void lcd_start(void)
{
    // startup steps from the datasheet to get it into 4 bit mode
    vTaskDelay(pdMS_TO_TICKS(50));
    lcd_send4(0x30, 0); esp_rom_delay_us(4500);
    lcd_send4(0x30, 0); esp_rom_delay_us(4500);
    lcd_send4(0x30, 0); esp_rom_delay_us(150);
    lcd_send4(0x20, 0);

    lcd_send(0x28, 0);   // 2 lines
    lcd_send(0x0C, 0);   // screen on no cursor
    lcd_send(0x06, 0);   // move right after each letter
    lcd_send(0x01, 0);   // clear the screen
    esp_rom_delay_us(2000);
}

// writes a whole line (row 0 = top   row 1 = bottom)
void lcd_line(int row, const char *text)
{
    // make the text exactly 16 letters (adds spaces so old text gets erased)
    char line[17];
    snprintf(line, 17, "%-16.16s", text);

    // go to the start of the line
    if (row == 0) {
        lcd_send(0x80, 0);
    } else {
        lcd_send(0xC0, 0);
    }

    // send the letters one by one
    for (int i = 0; i < 16; i++) {
        lcd_send(line[i], lcd_rs);
    }
}
