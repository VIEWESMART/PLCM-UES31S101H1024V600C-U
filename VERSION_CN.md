# 版本声明

[English](./VERSION.md)

| 项目 | 内容 |
|------|------|
| 产品 | PLCM-UES31S101H1024V600C-U（VIEWE 10.1" 1024×600 ESP32-S31 智能显示模组） |
| 仓库版本 | **1.0.0** |
| 发布日期 | 2026-12-11 |
| 板级支持包 | [viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u) `^1.0.0`（当前已发布最新版：1.0.1） |
| 原理图 | UES31S101H1024V600C-U_V1.1 |
| ESP-IDF | master，编译带 `--preview`（示例声明 `idf >= 5.5.0`；`20_brookesia` 声明 `>= 6.2.0`） |
| 许可证 | Apache-2.0 |

## 适用范围

仓库版本针对本仓库的内容：产品文档（README.md、README_CN.md）、`examples/` 下的示例，以及之后加入仓库的文档、图片和图纸。它与 BSP 组件的版本相互独立。示例以 `^1.0.0` 依赖乐鑫组件注册表上的 BSP，因此 BSP 发布新的 1.0.x 版本时，仓库版本不需要跟着改。

## 版本规则

本仓库采用[语义化版本](https://semver.org/lang/zh-CN/)（`主版本号.次版本号.修订号`）：

* **主版本号**：不兼容的变更，例如删除或重命名用户依赖的示例，或硬件改版导致现有示例不再适用。
* **次版本号**：向后兼容的新增内容，例如新增示例、新增文档（规格书、原理图、2D 图）或新增图片。
* **修订号**：不增加功能的修复和文档更正。

每次发布都记录在 [CHANGELOG_CN.md](./CHANGELOG_CN.md) 中，并在 Git 中打标签 `vX.Y.Z`（例如 `v1.0.0`）。

## 发布步骤

1. 更新本文件和 [VERSION.md](./VERSION.md) 中的仓库版本。
2. 在 [CHANGELOG_CN.md](./CHANGELOG_CN.md) 和 [CHANGELOG.md](./CHANGELOG.md) 中添加本次发布记录。
3. 提交后，在该提交上创建标签 `vX.Y.Z` 并推送标签。
