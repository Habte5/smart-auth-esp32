// smart authentication system
// type a 4 digit code
// right code = green + mpu readings   wrong code = red   * = clear

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_devices.h"
#include "io_hal.h"

char password[] = "1234";   // the right code
char entered[5];            // what was typed (4 digits + end of string)
int count = 0;              // how many digits typed


void wait_ms(int ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

// forget what was typed
void reset_code(void)
{
    memset(entered, 0, 5);
    count = 0;
}

// blue led and the enter code message
void idle_screen(void)
{
    rgb_blue();
    lcd_line(0, "Enter Key Code:");
    lcd_line(1, "");
}

// shows accel or gyro or temp for 3 seconds (updates every second)
// 1 = accel   2 = gyro   3 = temp
void sensor_screen(int which)
{
    char top[32];
    char bottom[32];
    mpu_data d;

    for (int i = 0; i < 3; i++) {
        if (mpu_read(&d) == 0) {
            lcd_line(0, "MPU error");
            lcd_line(1, "");
            printf("couldnt read the mpu\n");
        } else {
            if (which == 1) {
                sprintf(top, "AX%.2f AY%.2f", d.ax, d.ay);
                sprintf(bottom, "AZ%.2f g", d.az);
            } else if (which == 2) {
                sprintf(top, "GX%.1f GY%.1f", d.gx, d.gy);
                sprintf(bottom, "GZ%.1f dps", d.gz);
            } else {
                sprintf(top, "Temperature:");
                sprintf(bottom, "%.2f C", d.temp);
            }
            lcd_line(0, top);
            lcd_line(1, bottom);

            printf("Accel X=%.2f Y=%.2f Z=%.2f g | Gyro X=%.2f Y=%.2f Z=%.2f dps | Temp=%.2f C\n",
                   d.ax, d.ay, d.az, d.gx, d.gy, d.gz, d.temp);
        }
        wait_ms(1000);
    }
}


void app_main(void)
{
    // set everything up
    rgb_start();
    keypad_start();
    i2c_start();
    i2c_scan();
    mpu_start();
    lcd_start();

    reset_code();
    idle_screen();

    int loops = 0;

    while (1) {
        char key = keypad_read();

        // * clears the code
        if (key == '*') {
            printf("PIN entry cleared.\n");
            reset_code();
            lcd_line(0, "Cleared!");
            lcd_line(1, "");
            wait_ms(1000);
            idle_screen();
        }

        // a number was pressed
        if (key >= '0' && key <= '9') {
            entered[count] = key;
            count++;
            printf("Key pressed (%d/4)\n", count);

            // show a * for every digit
            if (count == 1) lcd_line(1, "*");
            if (count == 2) lcd_line(1, "**");
            if (count == 3) lcd_line(1, "***");
            if (count == 4) lcd_line(1, "****");
        }

        // 4 digits typed so check the code
        if (count == 4) {
            if (strcmp(entered, password) == 0) {
                // right code
                printf("Access Granted\n");
                rgb_green();
                lcd_line(0, "Access Granted!");
                lcd_line(1, "");
                wait_ms(5000);
                rgb_off();

                sensor_screen(1);   // accel
                sensor_screen(2);   // gyro
                sensor_screen(3);   // temp
            } else {
                // wrong code
                printf("Access Denied\n");
                rgb_red();
                lcd_line(0, "Access Denied!");
                lcd_line(1, "");
                wait_ms(2000);
            }
            reset_code();
            idle_screen();
        }

        // print system running about every 2 seconds (100 loops x 20ms)
        loops++;
        if (loops >= 100) {
            printf("System running...\n");
            loops = 0;
        }

        wait_ms(20);
    }
}
