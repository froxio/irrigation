cmake_minimum_required(VERSION 3.16)

set(ESP_MATTER_PATH $ENV{ESP_MATTER_PATH})
set(MATTER_SDK_PATH ${ESP_MATTER_PATH}/connectedhomeip/connectedhomeip)

set(EXTRA_COMPONENT_DIRS
    ${ESP_MATTER_PATH}/components
    ${MATTER_SDK_PATH}/config/esp32/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(irrigation)

# Required by all esp-matter examples: tells CHIP headers to use CHIPBuildConfig.h
# which defines CHIP_CONFIG_ENABLE_READ_CLIENT=1 and other build-time config.
# Without this, ReadClient.h compiles to nothing and esp_matter_client.cpp breaks.
idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++17;-Os;-DCHIP_HAVE_CONFIG_H;-Wno-overloaded-virtual" APPEND)
idf_build_set_property(C_COMPILE_OPTIONS "-Os" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-format-nonliteral;-Wno-format-security" APPEND)
