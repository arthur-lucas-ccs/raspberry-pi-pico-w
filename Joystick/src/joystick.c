#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ssd1306.h"
#include "ssd1306_i2c.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "pico/multicore.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"


#define SSD1306_WIDTH 128
#define SSD1306_HEIGHT 64 
#define SSD1306_BUFFER_SIZE ((SSD1306_WIDTH * SSD1306_HEIGHT) / 8)
#define ADC_Y 26 
#define ADC_X 27
#define OPTIONS 3 
#define BTN_A_PIN 5
#define BTN_B_PIN 6
#define SW 22
#define BUZZER_PIN 21

uint voltar;
uint up_down = 1;
uint16_t led_nivel = 100;
const uint I2C_SDA = 14;
const uint I2C_SCL = 15;
const uint LED = 12;
const uint16_t PERIOD_1 = 2000;
const uint16_t LED_STEP = 100;
const uint LED_B = 13;
const uint LED_R = 11;
const int ADC_CHANNEL_0 = 0; 
const int ADC_CHANNEL_1 = 1; 
const uint16_t PERIOD = 4096;
const float DIVIDER_PWM = 16.0;
uint16_t led_b_level, led_r_level = 100; 
uint slice_led_b, slice_led_r;       

volatile bool SW_state = 0;
bool A_state = false;
bool B_state = false;
volatile int selected_option;
uint16_t vrx_value, vry_value, sw_value;

void verifica_SW(){
  gpio_init(SW);
  gpio_set_dir(SW, GPIO_IN);
  gpio_pull_up(SW);
  SW_state = !gpio_get(SW);
  sleep_ms(100);
}


const uint star_wars_notes[] = {
    330, 330, 330, 262, 392, 523, 330, 262,
    392, 523, 330, 659, 659, 659, 698, 523,
    415, 349, 330, 262, 392, 523, 330, 262,
    392, 523, 330, 659, 659, 659, 698, 523,
    415, 349, 330, 523, 494, 440, 392, 330,
    659, 784, 659, 523, 494, 440, 392, 330,
    659, 659, 330, 784, 880, 698, 784, 659,
    523, 494, 440, 392, 659, 784, 659, 523,
    494, 440, 392, 330, 659, 523, 659, 262,
    330, 294, 247, 262, 220, 262, 330, 262,
    330, 294, 247, 262, 330, 392, 523, 440,
    349, 330, 659, 784, 659, 523, 494, 440,
    392, 659, 784, 659, 523, 494, 440, 392
};


const uint note_duration[] = {
    500, 500, 500, 350, 150, 300, 500, 350,
    150, 300, 500, 500, 500, 500, 350, 150,
    300, 500, 500, 350, 150, 300, 500, 350,
    150, 300, 650, 500, 150, 300, 500, 350,
    150, 300, 500, 150, 300, 500, 350, 150,
    300, 650, 500, 350, 150, 300, 500, 350,
    150, 300, 500, 500, 500, 500, 350, 150,
    300, 500, 500, 350, 150, 300, 500, 350,
    150, 300, 500, 350, 150, 300, 500, 500,
    350, 150, 300, 500, 500, 350, 150, 300,
};


void pwm_init_buzzer(uint pin) {
    gpio_set_function(pin, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(pin);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 4.0f); 
    pwm_init(slice_num, &config, true);
    pwm_set_gpio_level(pin, 0); 
}
void play_tone(uint pin, uint frequency, uint duration_ms) {
    uint slice_num = pwm_gpio_to_slice_num(pin);
    uint32_t clock_freq = clock_get_hz(clk_sys);
    uint32_t top = clock_freq / frequency - 1;

    pwm_set_wrap(slice_num, top);
    pwm_set_gpio_level(pin, top / 2); 

    sleep_ms(duration_ms);

    pwm_set_gpio_level(pin, 0); 
    sleep_ms(50); 
}
void play_star_wars(uint pin) {
  int i = 0;
  int sair = 0;
    do{
      verifica_SW();
      sair = SW_state;
      sleep_ms(0);
      if (star_wars_notes[i] == 0) {
        sair = SW_state;
        sleep_ms(note_duration[i]);
      } else {
        sair = SW_state;
        play_tone(pin, star_wars_notes[i], note_duration[i]);
      }
      i++;
    }while((i <= (sizeof(star_wars_notes) / sizeof(star_wars_notes[0]))) && sair != 1);
}

void setup_pwm()
{
    uint slice;
    gpio_set_function(LED, GPIO_FUNC_PWM); 
    slice = pwm_gpio_to_slice_num(LED);   
    pwm_set_clkdiv(slice, DIVIDER_PWM);   
    pwm_set_wrap(slice, PERIOD);          
    pwm_set_gpio_level(LED, led_nivel);   
    pwm_set_enabled(slice, true);          
}
void setup_pwm_led(uint led, uint *slice, uint16_t level){
  gpio_set_function(led, GPIO_FUNC_PWM); 
  *slice = pwm_gpio_to_slice_num(led);   
  pwm_set_clkdiv(*slice, DIVIDER_PWM);   
  pwm_set_wrap(*slice, PERIOD);          
  pwm_set_gpio_level(led, level);        
  pwm_set_enabled(*slice, true);         
}


ssd1306_t ssd;


struct render_area frame_area = {
  .start_column = 0,
  .end_column = SSD1306_WIDTH - 1,
  .start_page = 0,
  .end_page = SSD1306_HEIGHT / 8 - 1
};


void EscreverTexto (const char *text[], int lines){
  uint8_t ssd_buffer[SSD1306_BUFFER_SIZE];
  memset (ssd_buffer, 0, SSD1306_BUFFER_SIZE);

  int y = 0;
  for (int i = 0; i < lines; i++){
    ssd1306_draw_string (ssd_buffer, 0, y, text[i]);
    y += 8;
  }
  render_on_display(ssd_buffer, &frame_area);
}


void Opcoes(int selected_option){
  verifica_SW();
  if(selected_option == 0){
    verifica_SW();
        if(SW_state == 1){
          do{
            sleep_ms(200);
            verifica_SW();
            joystick_read_axis(&vrx_value, &vry_value);
            pwm_set_gpio_level(LED_B, vrx_value); 
            pwm_set_gpio_level(LED_R, vry_value);
            const char *text[] = {
            "APERTE O",
            "JOYSTICK",
            "PARA SAIR"
            };
            EscreverTexto(text, sizeof(text) / sizeof (text[0]));
          }while(SW_state != 1);
          setup_pwm_led(LED_B, &slice_led_b, 0); 
          setup_pwm_led(LED_R, &slice_led_r, 0); 
  }else{
    const char *text[] = {
      "SELECT OPCAO 1",
      "OPCAO 2",
      "OPCAO 3",
      "",
      "",
      "USE O JOY PARA",
      "SELECIONAR"
    };
    EscreverTexto(text, sizeof(text) / sizeof (text[0]));
    }  
  }else if(selected_option == 1){
    verifica_SW();
        if(SW_state == 1){
          do{
            sleep_ms(100);
            verifica_SW();
            const char *text[] = {
              "APERTE O",
              "JOYSTICK",
              "PARA SAIR"
            };
            EscreverTexto(text, sizeof(text) / sizeof (text[0]));
            play_star_wars(BUZZER_PIN);
          }while(false);
  }else{
    const char *text[] = {
      "OPCAO 1",
      "SELECT OPCAO 2",
      "OPCAO 3",
      "",
      "",
      "USE O JOY PARA",
      "SELECIONAR"

    };
    EscreverTexto(text, sizeof(text) / sizeof (text[0]));
  }
  }else if(A_state == 1){
    verifica_SW();
        if(SW_state == 1){
          do{
            sleep_ms(200);
            verifica_SW();
            const char *text[] = {
            "APERTE O",
            "JOYSTICK",
            "PARA SAIR"
            };
            EscreverTexto(text, sizeof(text) / sizeof (text[0]));
          }while(SW_state != 1);
  }else{
    const char *text[] = {
    "APERTE ",
    "O JOYSTICK"
    "PARA SAIR"
    };
    EscreverTexto(text, sizeof(text) / sizeof (text[0]));
  }
  }else if(selected_option == 2){
    verifica_SW();
    if(SW_state == 1){
      setup_pwm();
      voltar = 0;
      const char *text[] = {
        "APERTE O",
        "JOYSTICK",
        "PARA SAIR"
        };
      EscreverTexto(text, sizeof(text) / sizeof (text[0]));
      do{
        sleep_ms(200);
        verifica_SW();
        pwm_set_gpio_level(LED, led_nivel); 
        sleep_ms(100);              
        if (SW_state == 1){
        voltar = SW_state;

        };    
        if (up_down && voltar == 0){
          verifica_SW();
          if (SW_state == 1){
            voltar = SW_state;
          };
          led_nivel += LED_STEP;
          if (led_nivel >= PERIOD && voltar ==0)
          verifica_SW();
          if (SW_state == 1){
          voltar = SW_state;
          };
          up_down = 0; 
          }else if(voltar){
            verifica_SW();
            if (SW_state == 1){
            voltar = SW_state;
            };
            led_nivel -= LED_STEP; 
            if (led_nivel <= LED_STEP && voltar == 0)
            up_down = 1; 
            }
          }while(voltar != 1);
  }else{
    pwm_set_gpio_level (LED, 0);
    voltar = 0;
    const char *text[] = {
      "OPCAO 1",
      "OPCAO 2",
      "SELECT OPCAO 3",
      "",
      "",
      "USE O JOY PARA",
      "SELECIONAR"
    };
    EscreverTexto(text, sizeof(text) / sizeof (text[0]));

  }
}
}

void joystick_read_axis(uint16_t *vrx_value, uint16_t *vry_value)
{
  adc_select_input(ADC_CHANNEL_0); 
  sleep_us(2);                     
  *vrx_value = adc_read();        

  
  adc_select_input(ADC_CHANNEL_1); 
  sleep_us(2);                     
  *vry_value = adc_read();         
}




int main() {
  stdio_usb_init();
  stdio_init_all();
  setup_pwm_led(LED_B, &slice_led_b, 0); 
  setup_pwm_led(LED_R, &slice_led_r, 0); 

  pwm_init_buzzer(BUZZER_PIN);
   
   
  i2c_init(i2c1, 400 * 1000);
  gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
  gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
  gpio_pull_up(I2C_SDA);
  gpio_pull_up(I2C_SCL);
    
  adc_init();
  adc_gpio_init(ADC_Y); 
  adc_gpio_init (ADC_X);

  uint16_t adc_y_raw, last_adc_y_raw = 2048; 
  ssd1306_init(&ssd, SSD1306_WIDTH, SSD1306_HEIGHT, 0x3C, i2c1);
  calculate_render_area_buffer_length(&frame_area);
  while (true) {
      adc_select_input(0); 
      adc_y_raw = adc_read();
      if (adc_y_raw > 3000 && last_adc_y_raw <= 3000) { 
          selected_option = (selected_option - 1 + OPTIONS) % OPTIONS;
      }
      if (adc_y_raw < 1000 && last_adc_y_raw >= 1000) { 
          selected_option = (selected_option + 1) % OPTIONS;
      }
        
      last_adc_y_raw = adc_y_raw; 
    Opcoes(selected_option);
    __sync_synchronize();
    printf ("\n%d\n", A_state);
    fflush(stdout);
  }
}
