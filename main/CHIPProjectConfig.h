#pragma once

// Unique pairing credentials — different discriminator from the lamp (3840)
#define CHIP_DEVICE_CONFIG_USE_TEST_SETUP_DISCRIMINATOR 2560
#define CHIP_DEVICE_CONFIG_USE_TEST_SETUP_PIN_CODE      73141520

// Unique PID so GHome treats this as a different product from the lamp (0x8000)
#define CHIP_DEVICE_CONFIG_DEVICE_VENDOR_ID  0xFFF1
#define CHIP_DEVICE_CONFIG_DEVICE_PRODUCT_ID 0x8001
