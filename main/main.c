
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "mqtt_client.h"


// ==========================================
// WIFI CONFIGURATION
// ==========================================

#define WIFI_SSID "*********"
#define WIFI_PASSWORD "*********"

// ==========================================
// MQTT CONFIGURATION
// ==========================================

#define MQTT_BROKER_URI \
    "mqtts://uc01a181.aka.ap-southeast-1.emqxsl.com:8883"

#define MQTT_USERNAME   "******"
#define MQTT_PASSWORD   "******"

#define MQTT_TOPIC      "esp32/led/control"


// ==========================================
// LED CONFIGURATION
// ==========================================

#define LED_GPIO GPIO_NUM_2


// ==========================================
// CERTIFICATE
// ==========================================

extern const uint8_t emqxsl_ca_crt_start[]
    asm("_binary_emqxsl_ca_crt_start");


// ==========================================
// GLOBAL VARIABLES
// ==========================================

static const char *TAG = "ESP32_PROJECT";

static EventGroupHandle_t wifi_event_group;

static esp_mqtt_client_handle_t mqtt_client = NULL;

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

#define MAX_RETRY 5

static int retry_count = 0;


// ==========================================
// WIFI EVENT HANDLER
// ==========================================

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START) {

        ESP_LOGI(TAG, "Connecting to WiFi...");
        esp_wifi_connect();
    }

    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED) {

        if (retry_count < MAX_RETRY) {

            esp_wifi_connect();
            retry_count++;

            ESP_LOGI(TAG, "Retrying WiFi...");
        }
        else {

            ESP_LOGE(TAG, "WiFi connection failed!");

            xEventGroupSetBits(
                wifi_event_group,
                WIFI_FAIL_BIT
            );
        }
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP) {

        ip_event_got_ip_t *event =
            (ip_event_got_ip_t *)event_data;

        ESP_LOGI(TAG, "WiFi Connected!");

        ESP_LOGI(TAG, "IP Address: " IPSTR,
                 IP2STR(&event->ip_info.ip));

        retry_count = 0;

        xEventGroupSetBits(
            wifi_event_group,
            WIFI_CONNECTED_BIT
        );
    }
}


// ==========================================
// WIFI INITIALIZATION
// ==========================================

static bool wifi_init_sta(void)
{
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(
        esp_event_loop_create_default()
    );

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg =
        WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            &wifi_event_handler,
            NULL
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            &wifi_event_handler,
            NULL
        )
    );

    wifi_config_t wifi_config = {0};

    snprintf(
        (char *)wifi_config.sta.ssid,
        sizeof(wifi_config.sta.ssid),
        "%s",
        WIFI_SSID
    );

    snprintf(
        (char *)wifi_config.sta.password,
        sizeof(wifi_config.sta.password),
        "%s",
        WIFI_PASSWORD
    );

    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA)
    );

    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config
        )
    );

    ESP_ERROR_CHECK(esp_wifi_start());

    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        portMAX_DELAY
    );

    if (bits & WIFI_CONNECTED_BIT) {

        ESP_LOGI(TAG, "WiFi connection successful!");
        return true;
    }

    ESP_LOGE(TAG, "Unable to connect to WiFi");

    return false;
}


// ==========================================
// LED INITIALIZATION
// ==========================================

static void led_init(void)
{
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&led_config));

    gpio_set_level(LED_GPIO, 0);

    ESP_LOGI(TAG, "LED initialized on GPIO 2");
}


// ==========================================
// LED CONTROL
// ==========================================

static void led_control(int state)
{
    ESP_ERROR_CHECK(
        gpio_set_level(LED_GPIO, state)
    );

    if (state == 1) {
        ESP_LOGI(TAG, "LED ON");
    }
    else {
        ESP_LOGI(TAG, "LED OFF");
    }
}


// ==========================================
// MQTT EVENT HANDLER
// ==========================================

static void mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{
    esp_mqtt_event_handle_t event =
        (esp_mqtt_event_handle_t)event_data;

    switch (event_id) {

        case MQTT_EVENT_CONNECTED:

            ESP_LOGI(TAG, "Connected to EMQX Cloud!");

            ESP_LOGI(TAG, "Subscribing to topic: %s",
                     MQTT_TOPIC);

            esp_mqtt_client_subscribe(
                event->client,
                MQTT_TOPIC,
                1
            );

            break;


        case MQTT_EVENT_SUBSCRIBED:

            ESP_LOGI(TAG, "MQTT subscription successful!");

            break;


       
case MQTT_EVENT_DATA:

    ESP_LOGI(TAG, "MQTT message received");

    // Check whether the complete message has arrived
    if (event->current_data_offset != 0 ||
        event->data_len != event->total_data_len) {

        ESP_LOGW(TAG, "Incomplete MQTT message");
        break;
    }

    // Verify the MQTT topic
    if (event->topic_len != strlen(MQTT_TOPIC) ||
        memcmp(event->topic, MQTT_TOPIC,
               event->topic_len) != 0) {

        ESP_LOGW(TAG, "Wrong MQTT topic");
        break;
    }

    // Create a clean command string
    char command[16];

    if (event->data_len >= sizeof(command)) {
        ESP_LOGW(TAG, "Command too long");
        break;
    }

    memcpy(command, event->data, event->data_len);
    command[event->data_len] = '\0';

    // Remove spaces and newline characters at the end
    int len = strlen(command);

    while (len > 0 &&
          (command[len - 1] == '\n' ||
           command[len - 1] == '\r' ||
           command[len - 1] == ' '  ||
           command[len - 1] == '\t')) {

        command[--len] = '\0';
    }

    // Remove spaces at the beginning
    int start = 0;

    while (command[start] == ' ' ||
           command[start] == '\t') {
        start++;
    }

    if (start > 0) {
        memmove(command, command + start,
                strlen(command + start) + 1);
    }

    ESP_LOGI(TAG, "Received command: [%s]", command);

    // Control LED
    if (strcmp(command, "ON") == 0) {

        led_control(1);

    }
    else if (strcmp(command, "OFF") == 0) {

        led_control(0);

    }
    else {

        ESP_LOGW(TAG, "Unknown command: [%s]", command);

    }

    break;


        case MQTT_EVENT_DISCONNECTED:

            ESP_LOGW(TAG, "Disconnected from EMQX Cloud");

            break;


        case MQTT_EVENT_ERROR:

            ESP_LOGE(TAG, "MQTT connection error");

            break;


        default:

            break;
    }
}


// ==========================================
// MQTT INITIALIZATION
// ==========================================

static void mqtt_app_start(void)
{
    ESP_LOGI(TAG, "Starting MQTT client...");

    const esp_mqtt_client_config_t mqtt_cfg = {

        .broker.address.uri = MQTT_BROKER_URI,

        .broker.verification.certificate =
            (const char *)emqxsl_ca_crt_start,

        .credentials.username = MQTT_USERNAME,

        .credentials.authentication.password =
            MQTT_PASSWORD
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);

    if (mqtt_client == NULL) {

        ESP_LOGE(TAG, "MQTT client initialization failed");

        return;
    }

    ESP_ERROR_CHECK(
        esp_mqtt_client_register_event(
            mqtt_client,
            ESP_EVENT_ANY_ID,
            mqtt_event_handler,
            NULL
        )
    );

    ESP_ERROR_CHECK(
        esp_mqtt_client_start(mqtt_client)
    );

    ESP_LOGI(TAG, "MQTT client started");
}


// ==========================================
// MAIN FUNCTION
// ==========================================

void app_main(void)
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_ERROR_CHECK(nvs_flash_erase());

        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Starting ESP32 MQTT LED project");

    // Step 1: Connect to WiFi
    if (!wifi_init_sta()) {
        ESP_LOGE(TAG, "Stopping because WiFi failed");
        return;
    }

    // Step 2: Initialize LED
    led_init();

    // Step 3: Start MQTT
    mqtt_app_start();

    ESP_LOGI(TAG, "System initialization completed");
}
