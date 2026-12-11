# Changelog

[中文版](./CHANGELOG_CN.md)

All notable changes to this repository are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this repository follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).
The current repository version is declared in [VERSION.md](./VERSION.md).

## [1.0.0] - 2026-12-11

### Added

* Initial repository with the Apache-2.0 license.
* ESP-IDF examples `01_display_touch` through `20_brookesia` under `examples/esp-idf/`, with English and Chinese guides.
* Bilingual product documentation: README.md (English) and README_CN.md (Chinese), covering product features, interface and connector pinouts, GPIO definition, the Ethernet-variant pin sharing, software examples, getting started, related documents and FAQ.
* Version declaration (VERSION.md / VERSION_CN.md) and this changelog (CHANGELOG.md / CHANGELOG_CN.md).

### Changed

* The BSP dependency of the examples changed from a local path (`override_path: "../../../../bsp_ues31s101h1024v600c_u"`) to `viewesmart/bsp_ues31s101h1024v600c_u` `^1.0.0` from the Espressif Component Registry, so the BSP is downloaded automatically on the first build.

### Removed

* Example `15_mp4_player`. The following examples keep their original folder numbers, so `15_avi_player` is the first video example.
