#ifndef __CAN_DRIVER_H__
#define __CAN_DRIVER_H__

#include "esp_err.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "esp_twai_types.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*can_rx_callback_t)(twai_node_handle_t handle,
                                  const twai_rx_done_event_data_t *edata,
                                  void *user_ctx);

esp_err_t can_driver_init(twai_node_handle_t *node_hdl,
                          gpio_num_t tx_gpio,
                          gpio_num_t rx_gpio,
                          can_rx_callback_t rx_cb);

esp_err_t can_driver_send(uint32_t id, uint8_t* data);

#ifdef __cplusplus
}
#endif

#endif // __CAN_DRIVER_H__
