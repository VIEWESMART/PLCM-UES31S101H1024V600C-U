# VIEWE SmartHome Hub UI 组件
#
# ui_viewe/ 是移植过来的 UI 源码（免接管原 LVGL Pro 的 ui/ 目录）
file(GLOB UI_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui_viewe/*.c")
file(GLOB FONT_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui_viewe/fonts/*.c")

# rgb_led.c 目前停用（板载 WS2812 不输出），文件保留但不参与编译：
# 这样连 RMT 外设都不会初始化，彻底排除它对 RGB 屏 GDMA / 中断的干扰。
# 需要恢复时把 "rgb_led.c" 加回下面的 SRCS 即可。
idf_component_register(
    SRCS "main.c" "net_manager.c" ${UI_SRCS} ${FONT_SRCS}
    INCLUDE_DIRS "." "ui_viewe"
    REQUIRES lvgl__lvgl bsp_ues31s101h1024v600c_u esp_timer
             esp_wifi esp_netif nvs_flash esp_event lwip
)

# managed_components 归组件管理器所有。全量清理后重新拉取
# espressif/esp_lvgl_adapter 会还原成 calloc()，bridge 对象落到 PSRAM，
# RGB ISR（CONFIG_LCD_RGB_ISR_IRAM_SAFE）拒绝注册，屏起不来。
# 补丁放在工程里，每次配置都重新打上，不依赖 managed_components 里的手工修改。
idf_build_get_property(python PYTHON)
idf_build_get_property(project_dir PROJECT_DIR)
set(_adapter_dir "${project_dir}/managed_components/espressif__esp_lvgl_adapter")
execute_process(
    COMMAND "${python}" "${CMAKE_CURRENT_LIST_DIR}/patch_lvgl_adapter_iram.py" "${_adapter_dir}"
    RESULT_VARIABLE _adapter_patch_rc
    OUTPUT_VARIABLE _adapter_patch_out
    ERROR_VARIABLE _adapter_patch_err
)
if(NOT _adapter_patch_rc EQUAL 0)
    message(FATAL_ERROR "esp_lvgl_adapter internal-RAM patch failed:\n${_adapter_patch_err}")
elseif(_adapter_patch_out)
    message(STATUS "${_adapter_patch_out}")
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    LV_LVGL_H_INCLUDE_SIMPLE
    UI_USE_REAL_FONTS=1
)
