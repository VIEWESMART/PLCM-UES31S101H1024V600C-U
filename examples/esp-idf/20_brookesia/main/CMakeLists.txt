idf_component_register(
    SRCS
        "main.cpp"
        "board_storage.cpp"
        "board_display.cpp"
        "apps/about_app.cpp"
        "apps/rgb_app.cpp"
        "apps/buttons_app.cpp"
        "apps/wifi_app.cpp"
    INCLUDE_DIRS
        "."
        "apps"
)

# Plugin registrars live in a static library. Without -u the linker drops
# the app .cpp files and the launcher stays empty (only the invisible Shell).
target_link_libraries(${COMPONENT_LIB} PRIVATE
    "-u about_app_provider"
    "-u rgb_app_provider"
    "-u buttons_app_provider"
    "-u wifi_app_provider"
    "-u board_display_device"
)

# service_helper 0.8.5 includes this header, which is not in the published
# hal_interface 0.8.2 package yet. Restore it on every configure.
set(hal_expansion_dir
    "${CMAKE_SOURCE_DIR}/managed_components/espressif__brookesia_hal_interface/include/brookesia/hal_interface/interfaces/expansion")
if(EXISTS "${CMAKE_SOURCE_DIR}/components/hal_overlay/module_manager.hpp")
    file(MAKE_DIRECTORY "${hal_expansion_dir}")
    file(COPY "${CMAKE_SOURCE_DIR}/components/hal_overlay/module_manager.hpp" DESTINATION "${hal_expansion_dir}")
endif()

# Shell themes and fonts are staged into ${PROJECT_DIR}/littlefs by system_super.
get_property(brookesia_runtime_app_stage_targets GLOBAL PROPERTY BROOKESIA_RUNTIME_APP_STAGE_TARGETS)
if(brookesia_runtime_app_stage_targets)
    list(REMOVE_DUPLICATES brookesia_runtime_app_stage_targets)
endif()
get_property(brookesia_system_super_stage_targets GLOBAL PROPERTY BROOKESIA_SYSTEM_SUPER_STAGE_TARGETS)
if(brookesia_system_super_stage_targets)
    list(REMOVE_DUPLICATES brookesia_system_super_stage_targets)
endif()

if(COMMAND littlefs_create_partition_image)
    littlefs_create_partition_image(
        littlefs_data
        ../littlefs
        FLASH_IN_PROJECT
        DEPENDS ${brookesia_runtime_app_stage_targets} ${brookesia_system_super_stage_targets}
    )
else()
    message(WARNING "joltwallet/littlefs is not in the build; shell resources will not be flashed")
endif()
