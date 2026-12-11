/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Mount the shell resource partition and publish it as the storage HAL
 * file system. System Super reads themes and fonts through that interface.
 *
 * Key-value preferences come from brookesia_hal_adaptor StorageDevice (NVS).
 * This file only publishes the LittleFS file-system HAL used for shell assets.
 */
#include "esp_littlefs.h"
#include "esp_log.h"

#include "brookesia/hal_interface/device.hpp"
#include "brookesia/hal_interface/interfaces/storage/file_system.hpp"

static const char *TAG = "board_storage";

static constexpr const char *kMountPoint = "/littlefs";
static constexpr const char *kPartition = "littlefs_data";

extern "C" esp_err_t board_storage_mount(void)
{
    esp_vfs_littlefs_conf_t conf = {};
    conf.base_path = kMountPoint;
    conf.partition_label = kPartition;
    conf.format_if_mount_failed = false;
    conf.dont_mount = false;
    const esp_err_t err = esp_vfs_littlefs_register(&conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mount %s at %s failed: %s", kPartition, kMountPoint, esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG, "mounted %s at %s", kPartition, kMountPoint);
    return ESP_OK;
}

namespace {

class BoardFsIface : public esp_brookesia::hal::storage::FileSystemIface {
public:
    static constexpr const char *NAME = "BoardStorage:FileSystem";

    BoardFsIface()
    {
        info_list_ = {
            {
                .fs_type = FileSystemType::LittleFS,
                .medium_type = MediumType::Flash,
                .mount_point = kMountPoint,
                .root_path = kMountPoint,
                .supports_directories = true,
            },
        };
    }

    bool get_capacity(const char *mount_point, Capacity &capacity) override
    {
        if (mount_point == nullptr || std::string(mount_point) != kMountPoint) {
            return false;
        }
        size_t total = 0;
        size_t used = 0;
        if (esp_littlefs_info(kPartition, &total, &used) != ESP_OK) {
            return false;
        }
        capacity.total_bytes = total;
        capacity.used_bytes = used;
        capacity.free_bytes = (total > used) ? (total - used) : 0;
        return true;
    }
};

class BoardStorageDevice : public esp_brookesia::hal::Device {
public:
    static constexpr const char *NAME = "BoardStorage";

    BoardStorageDevice()
        : esp_brookesia::hal::Device(NAME)
    {
    }

    bool probe() override
    {
        return true;
    }

    std::vector<esp_brookesia::hal::InterfaceSpec> get_interface_specs() const override
    {
        return {{esp_brookesia::hal::storage::FileSystemIface::NAME, BoardFsIface::NAME}};
    }

    bool on_init() override
    {
        interfaces_.emplace(BoardFsIface::NAME, std::make_shared<BoardFsIface>());
        return true;
    }

    void on_deinit() override
    {
        interfaces_.clear();
    }
};

BROOKESIA_PLUGIN_REGISTER(
    esp_brookesia::hal::Device, BoardStorageDevice, std::string(BoardStorageDevice::NAME));

} // namespace
