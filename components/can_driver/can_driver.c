#include <stdio.h>
#include "can_driver.h"
#include <string.h>

static twai_node_handle_t node_hdl = NULL;

esp_err_t can_driver_init(twai_node_handle_t *node_out,
                          gpio_num_t tx_gpio,
                          gpio_num_t rx_gpio,
                          can_rx_callback_t rx_cb)
{
    twai_onchip_node_config_t node_config = {
        .io_cfg.tx = tx_gpio,
        .io_cfg.rx = rx_gpio,
        .bit_timing.bitrate = 200000,
        .tx_queue_depth = 5,
    };

    ESP_ERROR_CHECK(twai_new_node_onchip(&node_config, &node_hdl));

    twai_event_callbacks_t user_cbs = {
        .on_rx_done = rx_cb,
    };

    ESP_ERROR_CHECK(twai_node_register_event_callbacks(node_hdl, &user_cbs, NULL));

    ESP_ERROR_CHECK(twai_node_enable(node_hdl));

    *node_out = node_hdl;
    return ESP_OK;
}

esp_err_t can_driver_send(uint32_t id, uint8_t *data)
{
    uint8_t send_buff[8];
    memcpy(send_buff, data, 8);
    twai_frame_t tx_msg = {
        .header.id = id,                 // Message ID
        .header.ide = true,              // Use 29-bit extended ID format
        .buffer = send_buff,             // Pointer to data to transmit
        .buffer_len = sizeof(send_buff), // Length of data to transmit
    };
    ESP_ERROR_CHECK(twai_node_transmit(node_hdl, &tx_msg, 0));
    return ESP_OK;
}
