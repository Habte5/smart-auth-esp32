#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "io_hal.h"

// led pins
#define red_pin 4
#define green_pin 5
#define blue_pin 6

// keypad pins (rows 9-12 columns 13-16)
int keypad_rows[4] = {9, 10, 11, 12};
int keypad_cols[4] = {13, 14, 15, 16};

// what each button is
char keypad_keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'},
};


// ---------- keypad ----------

void keypad_start(void)
{
    for (int i = 0; i < 4; i++) {
        // rows are outputs and stay high
        gpio_reset_pin(keypad_rows[i]);
        gpio_set_direction(keypad_rows[i], GPIO_MODE_OUTPUT);
        gpio_set_level(keypad_rows[i], 1);

        // columns are inputs with pullup so they read 1 until a key is pressed
        gpio_reset_pin(keypad_cols[i]);
        gpio_set_direction(keypad_cols[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(keypad_cols[i], GPIO_PULLUP_ONLY);
    }
}

// checks the whole keypad once
// sets one row low at a time and looks for a column that went low
char keypad_scan(void)
{
    for (int r = 0; r < 4; r++) {
        gpio_set_level(keypad_rows[r], 0);
        esp_rom_delay_us(10);   // tiny wait so the pin settles

        for (int c = 0; c < 4; c++) {
            if (gpio_get_level(keypad_cols[c]) == 0) {
                gpio_set_level(keypad_rows[r], 1);
                return keypad_keys[r][c];   // found the key
            }
        }

        gpio_set_level(keypad_rows[r], 1);
    }
    return 0;   // nothing pressed
}

char keypad_read(void)
{
    char key = keypad_scan();
    if (key == 0) {
        return 0;   // nothing pressed
    }

    // wait 20ms and check again so a bouncy button doesnt count twice
    vTaskDelay(pdMS_TO_TICKS(20));
    if (keypad_scan() != key) {
        return 0;
    }

    // wait until the key is let go so holding it only counts once
    while (keypad_scan() != 0) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    return key;
}


// ---------- rgb led ----------

void rgb_start(void)
{
    gpio_reset_pin(red_pin);
    gpio_reset_pin(green_pin);
    gpio_reset_pin(blue_pin);
    gpio_set_direction(red_pin, GPIO_MODE_OUTPUT);
    gpio_set_direction(green_pin, GPIO_MODE_OUTPUT);
    gpio_set_direction(blue_pin, GPIO_MODE_OUTPUT);
    rgb_off();
}

// my led is common anode so 0 = on and 1 = off
// the ! flips it so the rest of the code still uses 1 = on
void rgb_set(int r, int g, int b)
{
    gpio_set_level(red_pin, !r);
    gpio_set_level(green_pin, !g);
    gpio_set_level(blue_pin, !b);
}

void rgb_blue(void)  { rgb_set(0, 0, 1); }
void rgb_green(void) { rgb_set(0, 1, 0); }
void rgb_red(void)   { rgb_set(1, 0, 0); }
void rgb_off(void)   { rgb_set(0, 0, 0); }
