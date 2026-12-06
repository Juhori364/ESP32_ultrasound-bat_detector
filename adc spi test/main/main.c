#include <stdio.h>
#include <stdint.h>
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"



spi_device_handle_t adc;

void ledc_init(void);

void app_main(void)
{
    ledc_init();

    spi_bus_config_t bus_cfg = {
        .mosi_io_num   = -1,       
        .miso_io_num   = 4,        
        .sclk_io_num   = 5,        
        .quadwp_io_num = -1,       
        .quadhd_io_num = -1,       
        .max_transfer_sz = 2,      
    };
    spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_DISABLED);

    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 4000000, 
        .mode           = 3,       
        .spics_io_num   = 6,       
        .queue_size     = 1,
    };
    spi_bus_add_device(SPI2_HOST, &dev_cfg, &adc);


    spi_transaction_t t = {
        .length = 16,                      
        .flags  = SPI_TRANS_USE_RXDATA,    
    };

    while (1) {
        spi_device_polling_transmit(adc, &t);  

        uint16_t raw    = (t.rx_data[0] << 8) | t.rx_data[1];   
        uint16_t sample = raw >> 2;                             
        printf("%u\n", sample);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void ledc_init(void){

    ledc_timer_config_t timer = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num       = LEDC_TIMER_0,
        .freq_hz         = 46000,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer);

    ledc_channel_config_t ch = {
        .gpio_num   = 17,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = LEDC_CHANNEL_0,
        .timer_sel  = LEDC_TIMER_0,
        .duty       = 512,
    };
    ledc_channel_config(&ch);
}