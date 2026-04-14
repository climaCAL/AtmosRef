#include "lvgl_port.h"

#include <sys/lock.h>
#include <sys/param.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "lvgl_port";

// LVGL configuration
#define LCD_H_RES 320
#define LCD_V_RES 480
#define LVGL_DRAW_BUF_LINES 20
#define LVGL_TICK_PERIOD_MS 2
#define LVGL_TASK_STACK_SIZE (4 * 1024)
#define LVGL_TASK_PRIORITY 2
#define LVGL_TASK_MAX_DELAY_MS 500
#define LVGL_TASK_MIN_DELAY_MS (1000 / CONFIG_FREERTOS_HZ)

static _lock_t s_lvgl_lock;

// Internal callbacks

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area,
                          lv_color_t *color_map)
{
    esp_lcd_panel_handle_t panel = (esp_lcd_panel_handle_t)drv->user_data;
    esp_lcd_panel_draw_bitmap(panel,
                              area->x1, area->y1,
                              area->x2 + 1, area->y2 + 1,
                              color_map);
}

static bool flush_ready_cb(esp_lcd_panel_io_handle_t io,
                           esp_lcd_panel_io_event_data_t *edata,
                           void *user_ctx)
{
    lv_disp_drv_t *drv = (lv_disp_drv_t *)user_ctx;
    lv_disp_flush_ready(drv);
    return false;
}

static void lvgl_touch_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    esp_lcd_touch_handle_t tp = (esp_lcd_touch_handle_t)drv->user_data;

    uint16_t x[1] = {0}, y[1] = {0};
    uint8_t cnt = 0;

    esp_lcd_touch_read_data(tp);
    bool pressed = esp_lcd_touch_get_coordinates(tp, x, y, NULL, &cnt, 1);

    if (pressed && cnt > 0)
    {
        data->point.x = x[0];
        data->point.y = y[0];
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
}

static void lvgl_tick_cb(void *arg)
{
    lv_tick_inc(LVGL_TICK_PERIOD_MS);
}

static void lvgl_task(void *arg)
{
    ESP_LOGI(TAG, "LVGL task started");
    while (1)
    {
        _lock_acquire(&s_lvgl_lock);
        uint32_t delay_ms = lv_timer_handler();
        _lock_release(&s_lvgl_lock);

        delay_ms = MAX(delay_ms, (uint32_t)LVGL_TASK_MIN_DELAY_MS);
        delay_ms = MIN(delay_ms, (uint32_t)LVGL_TASK_MAX_DELAY_MS);
        usleep(delay_ms * 1000);
    }
}

// Public API

lv_disp_t *lvgl_port_init(esp_lcd_panel_handle_t panel,
                          esp_lcd_panel_io_handle_t io,
                          esp_lcd_touch_handle_t tp)
{
    ESP_LOGI(TAG, "Initialize LVGL");
    lv_init();

    /* Draw buffers (DMA-capable memory) */
    size_t buf_sz = LCD_H_RES * LVGL_DRAW_BUF_LINES * sizeof(lv_color_t);
    void *buf1 = spi_bus_dma_memory_alloc(SPI2_HOST, buf_sz, 0);
    void *buf2 = spi_bus_dma_memory_alloc(SPI2_HOST, buf_sz, 0);
    assert(buf1 && buf2);

    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2,
                          LCD_H_RES * LVGL_DRAW_BUF_LINES);

    /* Display driver */
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_H_RES;
    disp_drv.ver_res = LCD_V_RES;
    disp_drv.flush_cb = lvgl_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    disp_drv.user_data = panel;
    lv_disp_t *display = lv_disp_drv_register(&disp_drv);

    /* Flush-done callback from panel IO → LVGL */
    const esp_lcd_panel_io_callbacks_t io_cbs = {
        .on_color_trans_done = flush_ready_cb,
    };
    ESP_ERROR_CHECK(
        esp_lcd_panel_io_register_event_callbacks(io, &io_cbs, &disp_drv));

    /* Touch input driver */
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.disp = display;
    indev_drv.read_cb = lvgl_touch_cb;
    indev_drv.user_data = tp;
    lv_indev_drv_register(&indev_drv);

    /* Periodic tick timer (2 ms) */
    ESP_LOGI(TAG, "Install LVGL tick timer");
    const esp_timer_create_args_t tick_args = {
        .callback = lvgl_tick_cb,
        .name = "lvgl_tick",
    };
    esp_timer_handle_t tick_timer;
    ESP_ERROR_CHECK(esp_timer_create(&tick_args, &tick_timer));
    ESP_ERROR_CHECK(
        esp_timer_start_periodic(tick_timer, LVGL_TICK_PERIOD_MS * 1000));

    /* LVGL task */
    ESP_LOGI(TAG, "Start LVGL task");
    xTaskCreate(lvgl_task, "lvgl", LVGL_TASK_STACK_SIZE, NULL,
                LVGL_TASK_PRIORITY, NULL);

    return display;
}

void lvgl_port_lock(void) { _lock_acquire(&s_lvgl_lock); }
void lvgl_port_unlock(void) { _lock_release(&s_lvgl_lock); }
