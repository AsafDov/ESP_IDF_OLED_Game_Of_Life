#include <stdio.h>
#include <stdlib.h>
#include <time.h>  
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "oled_driver.h"
#include "sdkconfig.h"

#define SCL_SPEED_HZ 100000
#define SCL_PIN GPIO_NUM_22
#define SDA_PIN GPIO_NUM_21

// OLED CONFIG
#define OLED_I2C_ADDRESS 0x3c
#define OLED_SCREEN_WIDTH 128
#define OLED_SCREEN_HEIGHT 64
#define OLED_STATUS_BAR_HEIGHT 16
#define OLED_CONTENT_HEIGHT (OLED_SCREEN_HEIGHT - OLED_STATUS_BAR_HEIGHT)
#define OLED_REFRESH_RATE_MS 100

// Globals:
static SemaphoreHandle_t s_display_update_available;
typedef struct {
        oled_handle_t oled_handle;
        int initial_living_cell_percentage;
    } game_of_life_params_t;

// Functions
void update_display_task(void* params)
{
    oled_handle_t oled_handle = (oled_handle_t)params;
    int frame_rate = oled_get_refresh_rate(oled_handle);
    while (1) {
        xSemaphoreTake(s_display_update_available, frame_rate/portTICK_PERIOD_MS);

        if (xSemaphoreTake(oled_get_frame_buffer_mutex(oled_handle), portMAX_DELAY) == pdTRUE) {
            if(oled_get_frame_buffer_updated(oled_handle)){
                oled_update_frame_buffer(oled_handle);
                oled_set_frame_buffer_updated(oled_handle, 0); // Reset the updated flag
            }
            xSemaphoreGive((oled_get_frame_buffer_mutex(oled_handle)));
        }
    }
};

void game_of_life_task(void* params)
{
    srand(time(NULL));
    game_of_life_params_t *gol_params = (game_of_life_params_t *)params;
    oled_handle_t oled_handle = gol_params->oled_handle;
    int initial_living_cell_percentage = gol_params->initial_living_cell_percentage;
    int pixel = 0, x = 0, y = 0, neighbors = 0;

    unsigned char *next_frame = (unsigned char *)malloc(oled_get_height(oled_handle) * oled_get_width(oled_handle) / 8);
    if (next_frame == NULL) {
        ESP_LOGI("GOL", "Memory allocation failed!");
    }
    memset(next_frame, 0, oled_get_height(oled_handle) * oled_get_width(oled_handle) / 8);
    
    // Generate First Frame
    for( x = 0; x < oled_get_width(oled_handle); x++ ){
        for( y = 16; y < oled_get_height(oled_handle); y++ ){
            if (rand() % 100 < initial_living_cell_percentage) { // 25% chance to be alive
                next_frame[x + (y / 8) * oled_get_width(oled_handle)] |= (1 << (y % 8));
            }
        }
    }
    oled_set_frame_buffer(oled_handle, next_frame);
    oled_set_frame_buffer_updated(oled_handle, 1);
    xSemaphoreGive(s_display_update_available);

    // Start main loop
    while (next_frame != NULL) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
        // Implement the Game of Life logic here
        // Check the frame buffer out with the mutex
        xSemaphoreTake(oled_get_frame_buffer_mutex(oled_handle), portMAX_DELAY);
        if (oled_get_frame_buffer_updated(oled_handle)) {
            xSemaphoreGive(oled_get_frame_buffer_mutex(oled_handle));
            continue; // Skip this iteration if the frame buffer is being updated
        }
        for( x = 0; x < oled_get_width(oled_handle); x++ ){
            for( y = 16; y < oled_get_height(oled_handle); y++ ){
            // Get pixel 
                pixel = get_frame_buffer_pixel_value(oled_handle, x, y);
                
                // Count Neighbors
                neighbors = get_frame_buffer_pixel_value(oled_handle, x - 1, y - 1) +
                get_frame_buffer_pixel_value(oled_handle, x,     y - 1) +
                get_frame_buffer_pixel_value(oled_handle, x + 1, y - 1) +
                get_frame_buffer_pixel_value(oled_handle, x - 1, y    ) +
                get_frame_buffer_pixel_value(oled_handle, x + 1, y    ) +
                get_frame_buffer_pixel_value(oled_handle, x - 1, y + 1) +
                get_frame_buffer_pixel_value(oled_handle, x,     y + 1) +
                get_frame_buffer_pixel_value(oled_handle, x + 1, y + 1);
                
                // Game rules
                // If 2 or 3 neighbors, it lives to fight another frame
                if (pixel && (neighbors == 2 || neighbors == 3)){
                    next_frame[x + (y / 8) * oled_get_width(oled_handle)] |= (1 << (y % 8));
                }
                // If less than 2 neighbors, or more than 3, it dies (becomes 0)
                else if (pixel && (neighbors < 2 || neighbors > 3)) {
                    next_frame[x + (y / 8) * oled_get_width(oled_handle)] &= ~(1 << (y % 8));
                }
                // If exactly 3 neighbors, it becomes alive (becomes 1)
                else if (!pixel && neighbors == 3) {
                    next_frame[x + (y / 8) * oled_get_width(oled_handle)] |= (1 << (y % 8));
                }
            }
        }
        oled_set_frame_buffer(oled_handle, next_frame);

        oled_set_frame_buffer_updated(oled_handle, 1);
        xSemaphoreGive(oled_get_frame_buffer_mutex(oled_handle));
        xSemaphoreGive(s_display_update_available);

    }
    free(next_frame);
    vTaskDelete(NULL);
}

void app_main(void)
{
    ESP_LOGI("I2C", "Configuring I2C Master");
    /* Configure and Initialize I2C Master */
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = 0,
        .scl_io_num = SCL_PIN, 
        .sda_io_num = SDA_PIN, 
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_LOGI("I2C", "Initializing I2C Master");
    static i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));

    /* Configure and Instantiate OLED device */
    ESP_LOGI("OLED", "Configuring OLED");
    oled_config_t oled_cfg = {
        .device_address = OLED_I2C_ADDRESS,
        .address_bit_length = I2C_ADDR_BIT_LEN_7,
        .width = OLED_SCREEN_WIDTH,
        .height = OLED_SCREEN_HEIGHT,
        .refresh_rate_ms = OLED_REFRESH_RATE_MS,
        .scl_speed_hz = SCL_SPEED_HZ,
    };
    ESP_LOGI("OLED", "Initializing OLED");
    oled_handle_t oled_handle = oled_init(&bus_handle, &oled_cfg);
    ESP_LOGI("OLED", "OLED Initialized");

    s_display_update_available = xSemaphoreCreateBinary();

    game_of_life_params_t* pGol_params = (game_of_life_params_t*)malloc(sizeof(game_of_life_params_t));
    *pGol_params = (game_of_life_params_t){
        .oled_handle = oled_handle,
        .initial_living_cell_percentage = 15, // Set your desired initial living cell percentage here
    };

    xTaskCreatePinnedToCore(update_display_task, "update_display_task", 2048, oled_handle, 5, NULL, 1);
    xTaskCreatePinnedToCore(game_of_life_task, "game_of_life_task", 3000, pGol_params, 5, NULL, 1);
}
