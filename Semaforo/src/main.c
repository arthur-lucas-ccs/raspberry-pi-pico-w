#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "ssd1306.h"
#include "ssd1306_i2c.h"
#include "hardware/i2c.h"

#define LED_R_PIN 13
#define LED_G_PIN 11
#define LED_B_PIN 12
#define SSD1306_WIDTH    128
#define SSD1306_HEIGHT   64
#define SSD1306_BUFFER_SIZE ((SSD1306_WIDTH * SSD1306_HEIGHT) / 8)
#define BTN_A_PIN 5


ssd1306_t ssd;


const uint I2C_SDA = 14;
const uint I2C_SCL = 15;


struct render_area frame_area = {
    .start_column = 0,
    .end_column = SSD1306_WIDTH - 1,
    .start_page = 0,
    .end_page = SSD1306_HEIGHT / 8 - 1
};


void SinalAberto() {
    gpio_put(LED_R_PIN, 0);
    gpio_put(LED_G_PIN, 1);
    gpio_put(LED_B_PIN, 0);
}

void SinalAtencao() {
    gpio_put(LED_R_PIN, 1);
    gpio_put(LED_G_PIN, 1);
    gpio_put(LED_B_PIN, 0);
}

void SinalFechado() {
    gpio_put(LED_R_PIN, 1);
    gpio_put(LED_G_PIN, 0);
    gpio_put(LED_B_PIN, 0);
}


int WaitWithRead(int timeMS) {
    for (int i = 0; i < timeMS; i += 100) {
        int A_state = !gpio_get(BTN_A_PIN);
        if (A_state == 1) {
            return 1;
        }
        sleep_ms(100);
    }
    return 0;
}


void EscreverTexto(const char *text[], int lines) {
    uint8_t ssd_buffer[SSD1306_BUFFER_SIZE];
    memset(ssd_buffer, 0, SSD1306_BUFFER_SIZE);

    int y = 0;
    for (int i = 0; i < lines; i++) {
        ssd1306_draw_string(ssd_buffer, 0, y,text[i]);
        y += 8; 
    }

    render_on_display(ssd_buffer, &frame_area);
}

void EscreverAtencao() {
    const char *text[] = {
        "  SINAL DE ATENCAO  ",
        "  PREPARE-SE        "
    };
    EscreverTexto(text, sizeof(text) / sizeof(text[0]));
}

void EscreverFechado() {
    const char *text[] = {
        "  SINAL FECHADO  ",
        "  AGUARDE        "
    };
    EscreverTexto(text, sizeof(text) / sizeof(text[0]));
}

void EscreverAberto() {
    const char *text[] = {
        "  SINAL ABERTO   ",
        "  ATRAVESSE COM  ",
        "  CUIDADO        "
    };
    EscreverTexto(text, sizeof(text) / sizeof(text[0]));
}

int main() {
    stdio_init_all();

    i2c_init(i2c1, 400 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    gpio_init(LED_R_PIN);
    gpio_set_dir(LED_R_PIN, GPIO_OUT);
    gpio_init(LED_G_PIN);
    gpio_set_dir(LED_G_PIN, GPIO_OUT);
    gpio_init(LED_B_PIN);
    gpio_set_dir(LED_B_PIN, GPIO_OUT);

    gpio_init(BTN_A_PIN);
    gpio_set_dir(BTN_A_PIN, GPIO_IN);
    gpio_pull_up(BTN_A_PIN);

    ssd1306_init(&ssd, SSD1306_WIDTH, SSD1306_HEIGHT, 0x3C, i2c1);
    calculate_render_area_buffer_length(&frame_area);

    while (true) {
        SinalFechado();
        EscreverFechado();
        int A_state = WaitWithRead(8000);

        if (A_state == 1) {
            SinalFechado();
            EscreverAtencao();
            sleep_ms(5000);
            SinalAberto();
            EscreverAberto();
            sleep_ms(8000);
        }

        SinalFechado();
        EscreverAtencao();
        sleep_ms(5000);

        SinalFechado();
        EscreverFechado();
        sleep_ms(8000);
    }
}
