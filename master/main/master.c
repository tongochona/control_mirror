#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "esp_twai.h"
#include "esp_twai_onchip.h"

#include "can_driver.h"
#include "app_driver.h"

#include "esp_log.h"

static bool twai_rx_cb(twai_node_handle_t handle, const twai_rx_done_event_data_t *edata, void *user_ctx)
{
    uint8_t recv_buff[8];
    twai_frame_t rx_frame = {
        .buffer = recv_buff,
        .buffer_len = sizeof(recv_buff),
    };
    if (ESP_OK == twai_node_receive_from_isr(handle, &rx_frame))
    {
        // receive ok, do something here
    }
    return false;
}

static twai_node_handle_t node_hdl = NULL;

QueueHandle_t xMailboxControl = NULL;
QueueHandle_t xMailboxFeedback = NULL;

EventGroupHandle_t xEventGroup = NULL;

void vTaskProcessed(void *pvParameters);
void vTaskReadCurrentAngle(void *pvParameters);
void vTaskReadControlAngle(void *pvParameters);
void vTaskDisplay(void *pvParameters);

void app_main(void)
{
    can_driver_init(&node_hdl, 5, 6, twai_rx_cb);
    app_driver_init();

    xMailboxControl = xQueueCreate(1, sizeof(uint32_t));
    xMailboxFeedback = xQueueCreate(1, sizeof(uint32_t));
    xEventGroup = xEventGroupCreate();

    xTaskCreate(vTaskProcessed, "Task Processed", 2048, NULL, 6, NULL);
    xTaskCreate(vTaskReadCurrentAngle, "Task Read Current Angle", 2048, NULL, 5, NULL);
    xTaskCreate(vTaskReadControlAngle, "Task Read Control Angle", 2048, NULL, 4, NULL);
    xTaskCreate(vTaskDisplay, "Task Display", 4096, NULL, 3, NULL);
}

void vTaskReadCurrentAngle(void *pvParameters)
{
    uint32_t angle = 0;
    while (1)
    {
        angle = app_driver_encoder_get_count(CURRENT_ANGLE);
        xQueueOverwrite(xMailboxFeedback, &angle);
        xEventGroupSetBits(xEventGroup, 0x01);
        vTaskDelay(pdMS_TO_TICKS(400)); // Send angle every second
    }
}
void vTaskReadControlAngle(void *pvParameters)
{
    uint32_t angle = 0;
    while (1)
    {
        angle = app_driver_encoder_get_count(DESIRED_ANGLE);
        xQueueOverwrite(xMailboxControl, &angle);
        xEventGroupSetBits(xEventGroup, 0x02);
        vTaskDelay(pdMS_TO_TICKS(400)); // Send angle every second
    }
}

void vTaskProcessed(void *pvParameters)
{
    uint32_t current_angle = 0;
    uint32_t desired_angle = 0;
    int8_t error = 0;
    uint8_t data[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    while (1)
    {
        // Wait for either bit 0x01 or 0x02 to be set
        xEventGroupWaitBits(
            xEventGroup,    // The event group being tested.
            0x03,           // The bits within the event group to wait for.
            pdTRUE,         // BIT_0 and BIT_4 should be cleared before returning.
            pdTRUE,         // Wait for either bit to be set.
            portMAX_DELAY); // Wait indefinitely.
        xQueuePeek(xMailboxFeedback, &current_angle, 0);
        xQueuePeek(xMailboxControl, &desired_angle, 0);

        error = (int8_t) desired_angle - current_angle;
        if (abs(error) > 2)
        {
            if (error >0) {
                data[7] = 1; // Forward
                
            }
            else {
                data[7] = 0; // Backward
            }
            can_driver_send(0x12345678, data);
            // printf("Current: %d, Desired: %d, Error: %d, Command sent: %d\n", current_angle, desired_angle, error, data[7]);
        }
        else {
            data[7] = 2; // Stop
            can_driver_send(0x12345678, data);
        }
    }
}

// Oled display task
void vTaskDisplay(void *pvParameters)
{
    uint32_t current_angle = 0;
    uint32_t desired_angle = 0;

    while (1)
    {
        xQueuePeek(xMailboxFeedback, &current_angle, portMAX_DELAY);
        xQueuePeek(xMailboxControl, &desired_angle, portMAX_DELAY);

        ESP_LOGI("Task Display", "Current Angle: %d, Desired Angle: %d", current_angle, desired_angle);
        app_driver_display_angle(current_angle, desired_angle);
        vTaskDelay(pdMS_TO_TICKS(500)); // Update display every 200ms
    }
}
