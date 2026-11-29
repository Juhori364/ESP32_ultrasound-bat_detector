#include "bsp/esp-bsp.h"
#include "lvgl.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_adc/adc_oneshot.h>
#include <esp_log.h>

#include "iot_button.h"
#include "button_gpio.h"

#define ADC_CHANNEL   ADC_CHANNEL_7
#define NUM_BARS      5
#define BAR_W         5
#define BAR_H         10
#define BAR_GAP       3

//display mode flag
typedef enum {displaymode1, displaymode2} displaymode;
static volatile displaymode current = displaymode1;

//Button definition
#define BUTTON_IO_NUM           16 
#define BUTTON_ACTIVE_LEVEL     0 

static const char *TAG = "BUTTON";
static void button_single_click_event_cb(void *arg, void *data);

void vBatteryTask(void *pvParam);
void vFourierTask(void *pvParam);
void vDisplayTask(void *pvParam);


void app_main(void)
{


    bsp_display_start();
    bsp_display_backlight_on();

    bsp_display_lock(0);
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x000000), 0);
    bsp_display_unlock();

    xTaskCreate(vBatteryTask, "battery", 4096, NULL, 5, NULL);

    const button_config_t btn_cfg = {
        .long_press_time = 5000,      // Long press time in milliseconds
        .short_press_time = 200,      // Short press time in milliseconds
    };

    const button_gpio_config_t btn_gpio_cfg = {
        .gpio_num = BUTTON_IO_NUM,
        .active_level = BUTTON_ACTIVE_LEVEL,
        .disable_pull = false,
    };

    // Button handle
    button_handle_t btn;

    // Create a new button device
    esp_err_t ret = iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &btn);

    ret = iot_button_register_cb(btn, BUTTON_SINGLE_CLICK, NULL, button_single_click_event_cb, NULL);
    ESP_ERROR_CHECK(ret);

}

static void button_single_click_event_cb(void *arg, void *data)
{
    ESP_LOGI(TAG, "Button single click!");
    
    if(current==displaymode1){
        current=displaymode2;
        bsp_display_lock(0);
        lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x111111), 0);
         bsp_display_unlock();

    } else {
        current = displaymode1;
        bsp_display_lock(0);
        lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x000000), 0);
        bsp_display_unlock();
    }

}

void vDisplayTask(void *pvParam){


    vTaskDelay(200);
}

void vBatteryTask(void *pvParam){

    
    //Create battery indicator objects
    lv_obj_t *bars[NUM_BARS];
    bsp_display_lock(0);
    for (int i = 0; i < NUM_BARS; i++) {
        bars[i] = lv_obj_create(lv_screen_active());
        lv_obj_set_size(bars[i], BAR_W, BAR_H);
        lv_obj_align(bars[i], LV_ALIGN_TOP_MID, ((i - 2) * (BAR_W + BAR_GAP))+100, 0);
        lv_obj_set_style_border_width(bars[i], 0, 0);
        lv_obj_set_style_bg_color(bars[i], lv_palette_darken(LV_PALETTE_GREY, 3), 0);

        //Disable scrolling to hide ugly grey dots
        lv_obj_remove_flag(bars[i], LV_OBJ_FLAG_SCROLLABLE);


    }


    bsp_display_unlock();

        //Adc setup
    adc_oneshot_unit_handle_t adc_handle;

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &adc_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, ADC_CHANNEL, &chan_cfg));

    while (1) {
        
        //"Battery" voltage monitor. Sets amount of battery indicator bars
        int adc_value;
        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_CHANNEL, &adc_value));
        ESP_LOGI("ADC", "%d", adc_value);

        int bars_lit;
        if (adc_value < 819) {
            bars_lit = 0;
        } else if (adc_value < 1638) {
            bars_lit = 1;
        } else if (adc_value < 2457) {
            bars_lit = 2;
        } else if (adc_value < 3276) {
            bars_lit = 3;
        } else if (adc_value < 4095) {
            bars_lit = 4;
        } else {
            bars_lit = 5;
        }
        
        //Color green the appropriate amount of bars on the indicator
        bsp_display_lock(0);

        for (int i = 0; i < NUM_BARS; i++) {
            if (i < bars_lit) {
                lv_obj_set_style_bg_color(bars[i], lv_color_hex(0x00FF00), 0);
            } else {
                lv_obj_set_style_bg_color(bars[i], lv_palette_darken(LV_PALETTE_GREY, 3), 0);
            }
        }
        bsp_display_unlock();

        vTaskDelay(pdMS_TO_TICKS(300));
    }
}