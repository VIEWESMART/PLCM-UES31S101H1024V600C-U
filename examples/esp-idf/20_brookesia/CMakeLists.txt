cmake_minimum_required(VERSION 3.16)

# Brookesia pulls a long Windows link line. Force Ninja response files.
if("${CMAKE_GENERATOR}" MATCHES "Ninja")
    set(CMAKE_NINJA_FORCE_RESPONSE_FILE 1 CACHE INTERNAL "")
endif()

# esp-idf-configdep maps one LVGL option onto a path containing the reserved
# Windows device name "aux". Keep configdep off on this host.
if(CMAKE_HOST_WIN32)
    set(CONFIGDEP_ENABLE 0 CACHE BOOL "Disable esp-idf-configdep for Windows AUX path compatibility" FORCE)
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(20_brookesia)

idf_build_set_property(COMPILE_OPTIONS "-Wno-error=stringop-truncation" APPEND)
# GCC 16 flags a false positive in brookesia_gui_interface's style resolver.
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=free-nonheap-object" APPEND)
