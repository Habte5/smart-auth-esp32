// i2c stuff for the mpu6050 and the lcd

#ifndef i2c_devices_h
#define i2c_devices_h

// one reading from the mpu
typedef struct {
    float ax, ay, az;   // acceleration in g
    float gx, gy, gz;   // gyro in degrees per second
    float temp;         // temperature in c
} mpu_data;

void i2c_start(void);
void i2c_scan(void);

void mpu_start(void);
int mpu_read(mpu_data *d);   // gives back 1 if it worked 0 if it failed

void lcd_start(void);
void lcd_line(int row, const char *text);

#endif
