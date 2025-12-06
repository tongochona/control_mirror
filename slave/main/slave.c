#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_twai.h"
#include "esp_twai_onchip.h"

#include "can_driver.h"
#include "esp_twai_types.h"

#include <string.h>
#include <inttypes.h>

#include "motor_driver.h"

QueueHandle_t can_rx_queue = NULL;

static bool twai_rx_cb(twai_node_handle_t handle, const twai_rx_done_event_data_t *edata, void *user_ctx)
{
    uint8_t recv_buff[8];
    BaseType_t xHigherPriorityTaskWoken;
    xHigherPriorityTaskWoken = pdFALSE;
    twai_frame_t rx_frame = {
        .buffer = recv_buff,
        .buffer_len = sizeof(recv_buff),
    };
    if (ESP_OK == twai_node_receive_from_isr(handle, &rx_frame))
    {
        xQueueSendFromISR(can_rx_queue, &rx_frame.buffer[7], &xHigherPriorityTaskWoken);
    }
    return xHigherPriorityTaskWoken == pdTRUE;
}

static twai_node_handle_t node_hdl = NULL;

void vTaskControlMotor(void *pvParameters);

void app_main(void)
{
    can_driver_init(&node_hdl, 2, 3, twai_rx_cb);

    motor_config_t motor_config = {
        .pwm_pin = 1,           // PWM output pin
        .forward_pin = 5,   // Forward direction control pin
        .backward_pin = 6, // Backward direction control pin
    };

    motor_driver_init(&motor_config);

    can_rx_queue = xQueueCreate(5, sizeof(uint8_t));

    xTaskCreate(vTaskControlMotor, "Task Control Motor", 2048, NULL, 5, NULL);
    

}

void vTaskControlMotor(void *pvParameters)
{
    uint8_t control_value = 0;
    int i=0;
    while (1)
    {
        xQueueReceive(can_rx_queue, &control_value, portMAX_DELAY);
        // Control motor based on control_value
        if(control_value==2){
            motor_stop();
            i++;
            printf("Motor stopped due to no new commands. %d\n", i);
        }
        else if (control_value==1)
        {
            motor_set_direction(true); 
            printf("Motor moving forward.\n");
        }else{
            motor_set_direction(false); 
            printf("Motor moving backward.\n");
        }
        
        
    }
}
