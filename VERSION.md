# Version Declaration

[中文版](./VERSION_CN.md)

| Item | Value |
|------|-------|
| Product | PLCM-UES31S101H1024V600C-U (VIEWE 10.1" 1024×600 ESP32-S31 smart display) |
| Repository version | **1.0.0** |
| Release date | 2026-12-11 |
| Board support package | [viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u) `^1.0.0` (latest published: 1.0.1) |
| Schematic | UES31S101H1024V600C-U_V1.1 |
| ESP-IDF | master with `--preview` (examples declare `idf >= 5.5.0`; `20_brookesia` declares `>= 6.2.0`) |
| License | Apache-2.0 |

## Scope

The repository version covers the contents of this repository: the product documentation (README.md, README_CN.md), the examples under `examples/`, and the documents, images and drawings added to the repository. It is independent of the BSP component version. The examples depend on the BSP from the Espressif Component Registry with `^1.0.0`, so a new 1.0.x BSP release is picked up without changing the repository version.

## Versioning rules

This repository follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html) (`MAJOR.MINOR.PATCH`):

* **MAJOR**: incompatible changes, such as removing or renaming examples that users depend on, or a hardware revision that existing examples no longer support.
* **MINOR**: new backward-compatible content, such as new examples, new documents (specification, schematic, 2D drawing), or new images.
* **PATCH**: fixes and documentation corrections that do not add features.

Each release is recorded in [CHANGELOG.md](./CHANGELOG.md) and tagged in Git as `vX.Y.Z` (for example `v1.0.0`).

## Release checklist

1. Update the repository version in this file and in [VERSION_CN.md](./VERSION_CN.md).
2. Add the release entry to [CHANGELOG.md](./CHANGELOG.md) and [CHANGELOG_CN.md](./CHANGELOG_CN.md).
3. Commit, then create the tag `vX.Y.Z` on that commit and push the tag.
