"""Re-apply the RGB ISR internal-RAM allocation fix to esp_lvgl_adapter.

managed_components is owned by the IDF Component Manager. A full clean that
re-fetches espressif/esp_lvgl_adapter 0.7.3 restores the upstream calloc(),
which lands the bridge object in PSRAM. CONFIG_LCD_RGB_ISR_IRAM_SAFE then
rejects it (user context not in internal RAM) and the display never starts.

Invoked from main/CMakeLists.txt on every configure. Idempotent: files that
already use heap_caps_calloc are left untouched, so mtimes stay stable.
"""

import sys
from pathlib import Path

# (relative path, upstream line, replacement, marker that means "already applied")
REPLACEMENTS = (
    (
        "src/display/bridge/v9/lvgl_bridge_v9.c",
        "esp_lv_adapter_display_bridge_v9_t *impl = calloc(1, sizeof(*impl));",
        "/* RGB ISR user context must live in internal RAM (CONFIG_LCD_RGB_ISR_IRAM_SAFE). */\n"
        "    esp_lv_adapter_display_bridge_v9_t *impl =\n"
        "        heap_caps_calloc(1, sizeof(*impl), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);",
        "heap_caps_calloc(1, sizeof(*impl), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)",
    ),
    (
        "src/display/bridge/v8/lvgl_bridge_v8.c",
        "esp_lv_adapter_display_bridge_v8_t *impl = calloc(1, sizeof(*impl));",
        "/* RGB ISR user context must live in internal RAM (CONFIG_LCD_RGB_ISR_IRAM_SAFE). */\n"
        "    esp_lv_adapter_display_bridge_v8_t *impl =\n"
        "        heap_caps_calloc(1, sizeof(*impl), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);",
        "heap_caps_calloc(1, sizeof(*impl), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)",
    ),
    (
        "src/display/bridge/common/display_bridge_common.c",
        "pipeline->elems = calloc(fb_count, sizeof(struct display_pipeline_buf));",
        "/* Frame-complete ISR walks these nodes with the cache disabled. */\n"
        "    pipeline->elems = heap_caps_calloc(fb_count, sizeof(struct display_pipeline_buf),\n"
        "                                       MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);",
        "heap_caps_calloc(fb_count, sizeof(struct display_pipeline_buf),",
    ),
)


def _newline(text: str) -> str:
    return "\r\n" if "\r\n" in text else "\n"


def patch_file(root: Path, rel: str, old: str, new: str, marker: str) -> str:
    path = root / rel
    if not path.is_file():
        raise SystemExit(f"missing {path}")

    text = path.read_text(encoding="utf-8")
    nl = _newline(text)
    old_nl = old.replace("\n", nl)
    new_nl = new.replace("\n", nl)
    marker_nl = marker.replace("\n", nl)

    if marker_nl in text:
        return "kept"

    count = text.count(old_nl)
    if count != 1:
        raise SystemExit(
            f"{path}: expected the upstream calloc once, found {count}. "
            "esp_lvgl_adapter layout changed; update patch_lvgl_adapter_iram.py."
        )

    path.write_bytes(text.replace(old_nl, new_nl, 1).encode("utf-8"))
    return "patched"


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {Path(sys.argv[0]).name} <esp_lvgl_adapter dir>")

    root = Path(sys.argv[1])
    if not root.is_dir():
        raise SystemExit(f"adapter directory not found: {root}")

    changed = []
    for rel, old, new, marker in REPLACEMENTS:
        status = patch_file(root, rel, old, new, marker)
        if status == "patched":
            changed.append(rel)

    if changed:
        print("patched esp_lvgl_adapter internal-RAM allocations: " + ", ".join(changed))
    else:
        print("esp_lvgl_adapter internal-RAM allocations already applied")


if __name__ == "__main__":
    main()
