# 变更记录

[English](./CHANGELOG.md)

本文件记录本仓库的所有重要变更。

格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，版本号遵循[语义化版本](https://semver.org/lang/zh-CN/)。当前仓库版本见 [VERSION_CN.md](./VERSION_CN.md)。

## [1.0.0] - 2026-12-11

### 新增

* 初始仓库，采用 Apache-2.0 许可证。
* `examples/esp-idf/` 下的 ESP-IDF 示例 `01_display_touch` 至 `20_brookesia`，每个示例带中英文说明。
* 中英文产品文档：README.md（英文）和 README_CN.md（中文），包括产品特性、接口和连接器引脚定义、GPIO 定义、以太网版本的引脚共用说明、软件示例、入门步骤、相关文档和常见问题。
* 版本声明（VERSION.md / VERSION_CN.md）和本变更记录（CHANGELOG.md / CHANGELOG_CN.md）。

### 变更

* 示例的 BSP 依赖由本地路径（`override_path: "../../../../bsp_ues31s101h1024v600c_u"`）改为乐鑫组件注册表上的 `viewesmart/bsp_ues31s101h1024v600c_u` `^1.0.0`，第一次编译时自动下载 BSP。

### 移除

* 示例 `15_mp4_player`。后面的示例保留原来的文件夹编号，因此 `15_avi_player` 是第一个视频示例。
