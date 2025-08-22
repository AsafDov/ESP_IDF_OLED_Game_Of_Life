#pragma once

#include <stdio.h>
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
    #endif
    /* declarations go here */
    
    #ifdef __cplusplus
}
#endif

/**
 * OLED driver for ESP IDF
 * Created by Asaf "Arliden The Bard"
 */

 
typedef struct oled *oled_handle_t;

typedef struct oled_config{
    uint16_t device_address;
    i2c_addr_bit_len_t address_bit_length;
    int width;
    int height;
    int refresh_rate_ms;
    uint32_t scl_speed_hz;
    i2c_master_dev_handle_t i2c_device_oled_handle;
} oled_config_t;

oled_handle_t oled_init(i2c_master_bus_handle_t* pBus_handle,oled_config_t* oled_cfg);
void oled_draw_bitmap(oled_handle_t oled_handle, int x0, int y0, const unsigned char* pBitmap, int bitmap_width, int bitmap_height);
void oled_flush_gddram(oled_handle_t oled_handle);
void oled_square_filled(oled_handle_t oled_handle, int x1, int y1, int x2, int y2);
int oled_get_refresh_rate(oled_handle_t oled_handle);
void oled_update_frame_buffer(oled_handle_t oled_handle);
SemaphoreHandle_t oled_get_frame_buffer_mutex(oled_handle_t oled_handle);
uint8_t oled_get_frame_buffer_updated(oled_handle_t oled_handle);
uint8_t oled_set_frame_buffer_updated(oled_handle_t oled_handle, uint8_t value);
int oled_get_width(oled_handle_t oled_handle);
int oled_get_height(oled_handle_t oled_handle);
int get_frame_buffer_pixel_value(oled_handle_t oled_handle, int x, int y);
void oled_set_frame_buffer(oled_handle_t oled_handle, unsigned char *frame);