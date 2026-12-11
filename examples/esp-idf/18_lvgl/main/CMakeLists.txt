# LVGL Pro 导出的界面。只编译 C 源文件，编辑器用的 CMake 不参与 IDF 构建。
file(GLOB_RECURSE UI_SOURCES "${CMAKE_CURRENT_LIST_DIR}/ui/*.c")

set(FONT_DIR "${CMAKE_CURRENT_LIST_DIR}/ui/fonts")
set(FONT_BINS
    "${FONT_DIR}/font_outfit_medium_14.bin"
    "${FONT_DIR}/font_outfit_medium_16.bin"
    "${FONT_DIR}/font_outfit_medium_20.bin"
    "${FONT_DIR}/font_outfit_medium_32.bin"
    "${FONT_DIR}/font_outfit_medium_48.bin"
    "${FONT_DIR}/font_outfit_medium_64.bin"
    "${FONT_DIR}/font_outfit_regular_64.bin"
    "${FONT_DIR}/font_outfit_regular_96.bin"
    "${FONT_DIR}/font_outfit_semibold_12.bin"
)

idf_component_register(
    SRCS "main.c" ${UI_SOURCES}
    INCLUDE_DIRS "." "ui"
    REQUIRES lvgl__lvgl bsp_ues31s101h1024v600c_u esp_timer
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)

foreach(font_bin ${FONT_BINS})
    target_add_binary_data(${COMPONENT_LIB} "${font_bin}" BINARY)
endforeach()
