/* 09_ethernet_basic — Ethernet link and IP address, using the board BSP.

   bsp_ethernet_init() (BSP bsp_ues31s101h1024v600c_u) installs the S31 internal
   EMAC + IP101GRI PHY driver with this board's RMII pins, attaches an esp-netif
   (DHCP client), registers the ETH_EVENT / IP_EVENT handlers and starts
   Ethernet. The BSP logs link up/down and the DHCP address itself (tag BSP_ETH).
   This app only starts it and prints the BSP runtime counters every 5 s.
*/
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "bsp/esp-bsp.h"

static const char *TAG = "eth_example";

#define STATS_PERIOD_MS 5000

void app_main(void)
{
#if !defined(CONFIG_BSP_ETHERNET)
    ESP_LOGE(TAG, "CONFIG_BSP_ETHERNET is disabled: this example needs the Ethernet board variant");
    return;
#else
    ESP_LOGI(TAG, "09_ethernet_basic: start Ethernet via bsp_ethernet_init()");
    esp_err_t err = bsp_ethernet_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bsp_ethernet_init failed: %s", esp_err_to_name(err));
        return;
    }

    /* Counters since init. link up but rx_frames stays 0 means the receive
     * path is broken (see bsp_ethernet_get_stats() in the BSP header). */
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(STATS_PERIOD_MS));
        bsp_eth_stats_t st = {0};
        if (bsp_ethernet_get_stats(&st) == ESP_OK) {
            ESP_LOGI(TAG, "link=%s link_up=%" PRIu32 " link_down=%" PRIu32 " rx_frames=%" PRIu32 " rx_bytes=%" PRIu32,
                     st.link_up ? "up" : "down", st.link_up_count, st.link_down_count, st.rx_frames, st.rx_bytes);
        }
    }
#endif
}