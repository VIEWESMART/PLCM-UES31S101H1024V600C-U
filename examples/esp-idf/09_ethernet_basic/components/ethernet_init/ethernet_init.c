/*
 * SPDX-FileCopyrightText: 2022-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 *
 * ESP32-S31 适配版：
 *  - 只保留内部 GMAC（S31 内置千兆 MAC，支持 RMII/RGMII），去掉旧版 SPI 以太网
 *    （DM9051/W5500/KSZ8851 驱动在 IDF master 里已移出 IDF，改为组件注册表安装）。
 *  - PHY 驱动统一使用 esp_eth_phy_new_generic()（IDF master 已删除各厂商 PHY 驱动），
 *    标准 802.3 PHY（IP101/LAN87xx/RTL8201/DP83848/KSZ80xx/YT8531 等）都走这一条。
 *  - 接口与引脚全部由 menuconfig 决定，默认值与 IDF 对 S31 的
 *    ETH_ESP32_EMAC_DEFAULT_CONFIG() 保持一致。
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "ethernet_init.h"
#include "esp_log.h"
#include "esp_check.h"
#include "sdkconfig.h"

static const char *TAG = "example_eth_init";

#if CONFIG_EXAMPLE_ETH_PHY_YT8531_INIT
/**
 * @brief YT8531 专有寄存器初始化（RGMII 必需）
 *
 * @param[in] eth_handle 以太网驱动句柄
 * @return ESP_OK 成功
 */
static esp_err_t eth_phy_yt8531_specific_init(esp_eth_handle_t eth_handle)
{
    // YT8531 被硬复位后会关掉自协商（手册未记载），这里重新打开
    bool auto_nego_en = true;
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_S_AUTONEGO, &auto_nego_en), TAG, "set auto negotiation failed");

    esp_eth_phy_reg_rw_data_t phy_reg = {.reg_value_p = NULL};
    uint32_t reg_val;
    phy_reg.reg_value_p = &reg_val;

    // RX 延时约 2ns：EXT_CHIP_CONFIG(0xA001) bit[8]
    reg_val = 0xA001;
    phy_reg.reg_addr = 0x1E;  // 扩展地址寄存器
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_WRITE_PHY_REG, &phy_reg), TAG, "write EXT addr reg (Chip_Config) failed");
    phy_reg.reg_addr = 0x1F;  // 扩展数据寄存器
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_READ_PHY_REG, &phy_reg), TAG, "read Chip_Config failed");
    reg_val |= (1U << 8);     // rxc_dly_en
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_WRITE_PHY_REG, &phy_reg), TAG, "write Chip_Config failed");

    // TX 延时约 2ns：EXT_RGMII_CONFIG1(0xA003) bits[7:0]
    reg_val = 0xA003;
    phy_reg.reg_addr = 0x1E;
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_WRITE_PHY_REG, &phy_reg), TAG, "write EXT addr reg (RGMII_Config1) failed");
    phy_reg.reg_addr = 0x1F;
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_READ_PHY_REG, &phy_reg), TAG, "read RGMII_Config1 failed");
    reg_val = (reg_val & ~0x00FFU) | (13U << 4) | (13U << 0);   // 13 档 x 150ps ≈ 1.95ns
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth_handle, ETH_CMD_WRITE_PHY_REG, &phy_reg), TAG, "write RGMII_Config1 failed");

    ESP_LOGI(TAG, "YT8531 RGMII delays configured: Rx ~2ns, Tx ~2ns");
    return ESP_OK;
}
#endif // CONFIG_EXAMPLE_ETH_PHY_YT8531_INIT

esp_err_t example_eth_phy_dump_regs(esp_eth_handle_t eth_handle)
{
    ESP_RETURN_ON_FALSE(eth_handle != NULL, ESP_ERR_INVALID_ARG, TAG, "invalid argument: eth_handle");

    const uint32_t reg_cnt = 0x20;
    uint32_t reg_val[4];
    ESP_LOGI(TAG, "---- PHY register dump (0x00 ~ 0x1F) ----");
    for (uint32_t base = 0; base < reg_cnt; base += 4) {
        for (uint32_t i = 0; i < 4; i++) {
            esp_eth_phy_reg_rw_data_t reg = {
                .reg_addr = base + i,
                .reg_value_p = &reg_val[i],
            };
            if (esp_eth_ioctl(eth_handle, ETH_CMD_READ_PHY_REG, &reg) != ESP_OK) {
                ESP_LOGW(TAG, "read PHY reg 0x%02" PRIx32 " failed", base + i);
                reg_val[i] = 0xFFFF;
            }
        }
        ESP_LOGI(TAG, "PHY[0x%02" PRIx32 "-0x%02" PRIx32 "]: 0x%04" PRIx32 " 0x%04" PRIx32 " 0x%04" PRIx32 " 0x%04" PRIx32,
                 base, base + 3, reg_val[0], reg_val[1], reg_val[2], reg_val[3]);
    }
    ESP_LOGI(TAG, "------------------------------------------");
    return ESP_OK;
}

/**
 * @brief 内部 GMAC 以太网初始化（S31：RMII / RGMII 由 menuconfig 选择）
 *
 * @param[out] eth_handle_out 初始化好的以太网驱动句柄
 * @return
 *          - ESP_OK 成功
 *          - ESP_ERR_INVALID_ARG 入参为空
 *          - ESP_FAIL 其它失败
 */
static esp_err_t eth_init_internal(esp_eth_handle_t *eth_handle_out)
{
    ESP_RETURN_ON_FALSE(eth_handle_out != NULL, ESP_ERR_INVALID_ARG, TAG, "invalid argument: eth_handle_out");

    // 通用 MAC / PHY 默认配置
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();

    // PHY 侧配置：地址、复位脚
    phy_config.phy_addr = CONFIG_EXAMPLE_ETH_PHY_ADDR;
    phy_config.reset_gpio_num = CONFIG_EXAMPLE_ETH_PHY_RST_GPIO;
#if CONFIG_EXAMPLE_ETH_PHY_RST_TIMING_EN
    phy_config.hw_reset_assert_time_us = CONFIG_EXAMPLE_ETH_PHY_RST_ASSERT_TIME_US;
    phy_config.post_hw_reset_delay_ms = CONFIG_EXAMPLE_ETH_PHY_RST_DELAY_MS;
#endif

    // 厂商相关 MAC 默认配置（S31 默认为 RGMII + 内置引脚表）
    eth_esp32_emac_config_t esp32_emac_config = ETH_ESP32_EMAC_DEFAULT_CONFIG();
    esp32_emac_config.smi_gpio.mdc_num = CONFIG_EXAMPLE_ETH_MDC_GPIO;
    esp32_emac_config.smi_gpio.mdio_num = CONFIG_EXAMPLE_ETH_MDIO_GPIO;

#if CONFIG_EXAMPLE_ETH_PHY_INTERFACE_RMII
    esp32_emac_config.interface = EMAC_DATA_INTERFACE_RMII;

#if CONFIG_EXAMPLE_ETH_RMII_CLK_INPUT
    esp32_emac_config.clock_config.rmii.clock_mode = EMAC_CLK_EXT_IN;
#else
    esp32_emac_config.clock_config.rmii.clock_mode = EMAC_CLK_OUT;
#endif
    esp32_emac_config.clock_config.rmii.clock_gpio = CONFIG_EXAMPLE_ETH_RMII_CLK_GPIO;

#if SOC_EMAC_USE_MULTI_IO_MUX
    esp32_emac_config.emac_dataif_gpio.rmii.tx_en_num = CONFIG_EXAMPLE_ETH_RMII_TX_EN_GPIO;
    esp32_emac_config.emac_dataif_gpio.rmii.txd0_num = CONFIG_EXAMPLE_ETH_RMII_TXD0_GPIO;
    esp32_emac_config.emac_dataif_gpio.rmii.txd1_num = CONFIG_EXAMPLE_ETH_RMII_TXD1_GPIO;
    esp32_emac_config.emac_dataif_gpio.rmii.crs_dv_num = CONFIG_EXAMPLE_ETH_RMII_CRS_DV_GPIO;
    esp32_emac_config.emac_dataif_gpio.rmii.rxd0_num = CONFIG_EXAMPLE_ETH_RMII_RXD0_GPIO;
    esp32_emac_config.emac_dataif_gpio.rmii.rxd1_num = CONFIG_EXAMPLE_ETH_RMII_RXD1_GPIO;
#endif // SOC_EMAC_USE_MULTI_IO_MUX
#endif // CONFIG_EXAMPLE_ETH_PHY_INTERFACE_RMII

#if CONFIG_EXAMPLE_ETH_PHY_INTERFACE_RGMII
    esp32_emac_config.interface = EMAC_DATA_INTERFACE_RGMII;

    esp32_emac_config.clock_config.rgmii.clock_rx_gpio = CONFIG_EXAMPLE_ETH_RGMII_RX_CLK_GPIO;
    esp32_emac_config.clock_config.rgmii.clock_tx_gpio = CONFIG_EXAMPLE_ETH_RGMII_TX_CLK_GPIO;
    esp32_emac_config.clock_config.rgmii.clock_phy_ref_gpio = CONFIG_EXAMPLE_ETH_RGMII_PHY_REF_CLK_GPIO;

#if SOC_EMAC_USE_MULTI_IO_MUX
    esp32_emac_config.emac_dataif_gpio.rgmii.tx_ctl_num = CONFIG_EXAMPLE_ETH_RGMII_TX_CTL_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.txd0_num = CONFIG_EXAMPLE_ETH_RGMII_TXD0_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.txd1_num = CONFIG_EXAMPLE_ETH_RGMII_TXD1_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.txd2_num = CONFIG_EXAMPLE_ETH_RGMII_TXD2_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.txd3_num = CONFIG_EXAMPLE_ETH_RGMII_TXD3_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.rx_ctl_num = CONFIG_EXAMPLE_ETH_RGMII_RX_CTL_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.rxd0_num = CONFIG_EXAMPLE_ETH_RGMII_RXD0_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.rxd1_num = CONFIG_EXAMPLE_ETH_RGMII_RXD1_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.rxd2_num = CONFIG_EXAMPLE_ETH_RGMII_RXD2_GPIO;
    esp32_emac_config.emac_dataif_gpio.rgmii.rxd3_num = CONFIG_EXAMPLE_ETH_RGMII_RXD3_GPIO;
#endif // SOC_EMAC_USE_MULTI_IO_MUX
#endif // CONFIG_EXAMPLE_ETH_PHY_INTERFACE_RGMII

    // 创建 MAC 实例
    esp_eth_mac_t *mac = esp_eth_mac_new_esp32(&esp32_emac_config, &mac_config);
    ESP_RETURN_ON_FALSE(mac != NULL, ESP_FAIL, TAG, "create MAC instance failed");

    // 创建 PHY 实例（通用 802.3 驱动）
    esp_eth_phy_t *phy = esp_eth_phy_new_generic(&phy_config);
    if (phy == NULL) {
        ESP_LOGE(TAG, "create PHY instance failed");
        mac->del(mac);
        return ESP_FAIL;
    }

    // 安装驱动
    esp_eth_handle_t eth_handle = NULL;
    esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy);
    if (esp_eth_driver_install(&config, &eth_handle) != ESP_OK) {
        ESP_LOGE(TAG, "Ethernet driver install failed");
        mac->del(mac);
        phy->del(phy);
        return ESP_FAIL;
    }

#if CONFIG_EXAMPLE_ETH_PHY_YT8531_INIT
    if (eth_phy_yt8531_specific_init(eth_handle) != ESP_OK) {
        ESP_LOGE(TAG, "YT8531 PHY specific initialization failed");
        esp_eth_driver_uninstall(eth_handle);
        mac->del(mac);
        phy->del(phy);
        return ESP_FAIL;
    }
#endif

#if CONFIG_EXAMPLE_ETH_PHY_REG_DUMP
    example_eth_phy_dump_regs(eth_handle);
#endif

    *eth_handle_out = eth_handle;
    return ESP_OK;
}

esp_err_t example_eth_init(esp_eth_handle_t *eth_handles_out[], uint8_t *eth_cnt_out)
{
    ESP_RETURN_ON_FALSE(eth_handles_out != NULL && eth_cnt_out != NULL, ESP_ERR_INVALID_ARG,
                        TAG, "invalid arguments: initialized handles array or number of interfaces");

    esp_eth_handle_t *eth_handles = calloc(1, sizeof(esp_eth_handle_t));
    ESP_RETURN_ON_FALSE(eth_handles != NULL, ESP_ERR_NO_MEM, TAG, "no memory");

    if (eth_init_internal(&eth_handles[0]) != ESP_OK) {
        free(eth_handles);
        ESP_LOGE(TAG, "internal Ethernet init failed");
        return ESP_FAIL;
    }

    *eth_handles_out = eth_handles;
    *eth_cnt_out = 1;
    return ESP_OK;
}

esp_err_t example_eth_deinit(esp_eth_handle_t *eth_handles, uint8_t eth_cnt)
{
    ESP_RETURN_ON_FALSE(eth_handles != NULL, ESP_ERR_INVALID_ARG, TAG, "array of Ethernet handles cannot be NULL");
    for (int i = 0; i < eth_cnt; i++) {
        esp_eth_mac_t *mac = NULL;
        esp_eth_phy_t *phy = NULL;
        if (eth_handles[i] != NULL) {
            esp_eth_get_mac_instance(eth_handles[i], &mac);
            esp_eth_get_phy_instance(eth_handles[i], &phy);
            ESP_RETURN_ON_ERROR(esp_eth_driver_uninstall(eth_handles[i]), TAG, "Ethernet %p uninstall failed", eth_handles[i]);
        }
        if (mac != NULL) {
            mac->del(mac);
        }
        if (phy != NULL) {
            phy->del(phy);
        }
    }
    free(eth_handles);
    return ESP_OK;
}
