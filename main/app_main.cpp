#include <nvs_flash.h>
#include <driver/gpio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <esp_matter.h>

#include <app/server/Server.h>
#include <app/clusters/on-off-server/on-off-server.h>

using namespace esp_matter;
using namespace esp_matter::attribute;
using namespace esp_matter::endpoint;
using namespace chip::app::Clusters;

static const char *TAG = "irrigation";

static constexpr gpio_num_t VALVE_GPIO      = GPIO_NUM_26;
static constexpr gpio_num_t RESET_BUTTON    = GPIO_NUM_0;  // BOOT button
static constexpr uint32_t   RESET_HOLD_SECS = 5;

static uint16_t valve_endpoint_id = 0;

// Called before each attribute write — drive the relay from the on_off value.
static esp_err_t attribute_update_cb(attribute::callback_type_t type,
                                     uint16_t endpoint_id,
                                     uint32_t cluster_id,
                                     uint32_t attribute_id,
                                     esp_matter_attr_val_t *val,
                                     void *priv_data)
{
    if (type != PRE_UPDATE) return ESP_OK;
    if (endpoint_id != valve_endpoint_id) return ESP_OK;
    if (cluster_id != OnOff::Id) return ESP_OK;
    if (attribute_id != OnOff::Attributes::OnOff::Id) return ESP_OK;

    bool open = val->val.b;
    gpio_set_level(VALVE_GPIO, open ? 1 : 0);
    ESP_LOGI(TAG, "Valve %s", open ? "OPEN" : "CLOSED");

    return ESP_OK;
}

static esp_err_t identification_cb(identification::callback_type_t type,
                                   uint16_t endpoint_id,
                                   uint8_t effect_id,
                                   uint8_t effect_variant,
                                   void *priv_data)
{
    ESP_LOGD(TAG, "Identify: endpoint=%d effect=%d", endpoint_id, effect_id);
    return ESP_OK;
}

extern "C" void app_main()
{
    // NVS is required by Matter for fabric/commissioning storage.
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    // Valve relay output — default LOW (closed) on boot so a reset doesn't
    // leave water running.
    gpio_config_t io = {
        .pin_bit_mask  = (1ULL << VALVE_GPIO),
        .mode          = GPIO_MODE_OUTPUT,
        .pull_up_en    = GPIO_PULLUP_DISABLE,
        .pull_down_en  = GPIO_PULLDOWN_DISABLE,
        .intr_type     = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    gpio_set_level(VALVE_GPIO, 0);

    // Build the Matter node.
    node::config_t node_config;
    node_t *node = node::create(&node_config, attribute_update_cb, identification_cb);
    if (!node) {
        ESP_LOGE(TAG, "Failed to create Matter node");
        return;
    }

    // On/Off Plug-In Unit is the Matter device type that maps to a
    // controllable outlet/appliance in Google Home — simplest fit for a valve.
    on_off_plug_in_unit::config_t valve_config;
    valve_config.on_off.on_off = false;  // start closed

    endpoint_t *ep = on_off_plug_in_unit::create(node, &valve_config, ENDPOINT_FLAG_NONE, NULL);
    if (!ep) {
        ESP_LOGE(TAG, "Failed to create valve endpoint");
        return;
    }
    valve_endpoint_id = endpoint::get_id(ep);
    ESP_LOGI(TAG, "Valve endpoint ID: %d", valve_endpoint_id);

    // Start the Matter stack. The setup QR code and manual pairing code are
    // printed to serial here — scan with the Google Home app to commission.
    ESP_ERROR_CHECK(esp_matter::start(NULL));

    // Hold the BOOT button (GPIO 0, active-low) for RESET_HOLD_SECS to
    // factory-reset and re-enter commissioning mode.
    xTaskCreate([](void *) {
        gpio_config_t btn = {
            .pin_bit_mask  = (1ULL << RESET_BUTTON),
            .mode          = GPIO_MODE_INPUT,
            .pull_up_en    = GPIO_PULLUP_ENABLE,
            .pull_down_en  = GPIO_PULLDOWN_DISABLE,
            .intr_type     = GPIO_INTR_DISABLE,
        };
        gpio_config(&btn);

        while (true) {
            if (gpio_get_level(RESET_BUTTON) == 0) {
                vTaskDelay(pdMS_TO_TICKS(RESET_HOLD_SECS * 1000));
                if (gpio_get_level(RESET_BUTTON) == 0) {
                    ESP_LOGW(TAG, "Factory reset triggered");
                    chip::Server::GetInstance().ScheduleFactoryReset();
                }
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }, "factory_reset", 2048, nullptr, 5, nullptr);

    ESP_LOGI(TAG, "Irrigation controller ready");
}
