/*
 * SPDX-FileCopyrightText: 2022-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */
#pragma once

#include "esp_eth_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Ethernet driver based on Espressif IoT Development Framework Configuration
 *
 * @param[out] eth_handles_out array of initialized Ethernet driver handles
 * @param[out] eth_cnt_out number of initialized Ethernets
 * @return
 *          - ESP_OK on success
 *          - ESP_ERR_INVALID_ARG when passed invalid pointers
 *          - ESP_ERR_NO_MEM when there is no memory to allocate for Ethernet driver handles array
 *          - ESP_FAIL on any other failure
 */
esp_err_t example_eth_init(esp_eth_handle_t *eth_handles_out[], uint8_t *eth_cnt_out);

/**
 * @brief De-initialize array of Ethernet drivers
 * @note All Ethernet drivers in the array must be stopped prior calling this function.
 *
 * @param[in] eth_handles array of Ethernet drivers to be de-initialized
 * @param[in] eth_cnt number of Ethernets drivers to be de-initialized
 * @return
 *          - ESP_OK on success
 *          - ESP_ERR_INVALID_ARG when passed invalid pointers
 */
esp_err_t example_eth_deinit(esp_eth_handle_t *eth_handles, uint8_t eth_cnt);

/**
 * @brief 打印 PHY 标准寄存器 0x00~0x1F（bring-up 排查用）
 *
 * @note 会占用 MDIO 总线，不要在 ISR 里调用。典型用途：
 *       0x02/0x03 是 PHY ID（IP101 为 0x0243 0x0C54），可确认地址扫描是否正确；
 *       0x01 是 BMSR，bit2 = link up、bit5 = autoneg done、bit3/4 由 0x11 等扩展寄存器给速度。
 *
 * @param[in] eth_handle 以太网驱动句柄
 * @return ESP_OK 成功
 */
esp_err_t example_eth_phy_dump_regs(esp_eth_handle_t eth_handle);

#ifdef __cplusplus
}
#endif
