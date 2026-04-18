#include "mqtt_commands.h"
#include "mqtt_client.h"
#include "device_info.h"
#include "credentials.h"
#include "nvs_manager.h"
#include "json_helper.h"
#include <esp_log.h>
#include <esp_err.h>
#include <string.h>
#include <stdlib.h>

static const char *TAG = "mqtt_commands";

#define MAX_COMMAND_HANDLERS  16
#define MAX_COMMAND_NAME_LEN  32

typedef struct {
    char name[MAX_COMMAND_NAME_LEN];
    command_handler_t handler;
} command_handler_entry_t;

static command_handler_entry_t s_handlers[MAX_COMMAND_HANDLERS];
static uint8_t s_handler_count = 0;

// Forward declarations for built-in commands
static esp_err_t cmd_get_status(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_get_device_info(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_set_wifi(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_set_mqtt(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_restart(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_get_sensors(const char *command_id, const char *params, char *response, size_t response_len);
static esp_err_t cmd_factory_reset(const char *command_id, const char *params, char *response, size_t response_len);

void mqtt_commands_init(void)
{
    memset(s_handlers, 0, sizeof(s_handlers));
    s_handler_count = 0;

    // Register built-in commands
    mqtt_commands_register("get_status", cmd_get_status);
    mqtt_commands_register("get_device_info", cmd_get_device_info);
    mqtt_commands_register("set_wifi", cmd_set_wifi);
    mqtt_commands_register("set_mqtt", cmd_set_mqtt);
    mqtt_commands_register("restart", cmd_restart);
    mqtt_commands_register("get_sensors", cmd_get_sensors);
    mqtt_commands_register("factory_reset", cmd_factory_reset);

    ESP_LOGI(TAG, "Command handlers initialized with %d commands", s_handler_count);
}

esp_err_t mqtt_commands_handle(const char *topic, int topic_len,
                               const char *data, int data_len)
{
    if (data == NULL || data_len <= 0) {
        ESP_LOGW(TAG, "Empty command data");
        return ESP_ERR_INVALID_ARG;
    }

    // Parse JSON command
    char command[64] = {0};
    char command_id[64] = {0};
    char params[256] = {0};

    int ret = json_parse_command(data, data_len, command, sizeof(command),
                                  command_id, sizeof(command_id),
                                  params, sizeof(params));
    if (ret < 0) {
        ESP_LOGE(TAG, "Failed to parse command JSON");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Received command: %s (ID: %s)", command, command_id);

    // Find and execute handler
    for (int i = 0; i < s_handler_count; i++) {
        if (strncmp(s_handlers[i].name, command, MAX_COMMAND_NAME_LEN) == 0) {
            char response[512] = {0};

            esp_err_t err = s_handlers[i].handler(command_id, params, response, sizeof(response));
            if (err != ESP_OK) {
                ESP_LOGE(TAG, "Command handler failed: %s", esp_err_to_name(err));
                snprintf(response, sizeof(response),
                        "{\"error\":\"handler failed\",\"code\":%d}", err);
            }

            // Publish response
            mqtt_client_publish_response(command_id, response);
            return ESP_OK;
        }
    }

    ESP_LOGW(TAG, "Unknown command: %s", command);
    char response[128];
    snprintf(response, sizeof(response),
            "{\"error\":\"unknown command\",\"command\":\"%s\"}", command);
    mqtt_client_publish_response(command_id, response);

    return ESP_ERR_NOT_FOUND;
}

esp_err_t mqtt_commands_register(const char *command, command_handler_t handler)
{
    if (command == NULL || handler == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_handler_count >= MAX_COMMAND_HANDLERS) {
        ESP_LOGE(TAG, "Command handler table full");
        return ESP_ERR_NO_MEM;
    }

    // Check for duplicates
    for (int i = 0; i < s_handler_count; i++) {
        if (strncmp(s_handlers[i].name, command, MAX_COMMAND_NAME_LEN) == 0) {
            ESP_LOGW(TAG, "Command already registered: %s", command);
            return ESP_ERR_DUPLICATE;
        }
    }

    strncpy(s_handlers[s_handler_count].name, command, MAX_COMMAND_NAME_LEN - 1);
    s_handlers[s_handler_count].handler = handler;
    s_handler_count++;

    ESP_LOGD(TAG, "Registered command: %s", command);
    return ESP_OK;
}

esp_err_t mqtt_commands_unregister(const char *command)
{
    if (command == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    for (int i = 0; i < s_handler_count; i++) {
        if (strncmp(s_handlers[i].name, command, MAX_COMMAND_NAME_LEN) == 0) {
            // Shift remaining handlers
            for (int j = i; j < s_handler_count - 1; j++) {
                memcpy(&s_handlers[j], &s_handlers[j + 1], sizeof(command_handler_entry_t));
            }
            s_handler_count--;
            ESP_LOGD(TAG, "Unregistered command: %s", command);
            return ESP_OK;
        }
    }

    return ESP_ERR_NOT_FOUND;
}

// Built-in command handlers

static esp_err_t cmd_get_status(const char *command_id, const char *params,
                                 char *response, size_t response_len)
{
    (void)params;

    mqtt_status_t mqtt_status;
    mqtt_client_get_status(&mqtt_status);

    snprintf(response, response_len,
            "{\"status\":\"ok\",\"mqtt_connected\":%s,\"uptime\":%llu}",
            mqtt_status.connected ? "true" : "false",
            (unsigned long long)(esp_timer_get_time() / 1000000));

    return ESP_OK;
}

static esp_err_t cmd_get_device_info(const char *command_id, const char *params,
                                      char *response, size_t response_len)
{
    (void)params;

    const char *device_id = get_device_id();
    const char *device_name = get_device_name();

    snprintf(response, response_len,
            "{\"device_id\":\"%s\",\"device_name\":\"%s\",\"firmware\":\"1.0.0\"}",
            device_id, device_name);

    return ESP_OK;
}

static esp_err_t cmd_set_wifi(const char *command_id, const char *params,
                              char *response, size_t response_len)
{
    char ssid[64] = {0};
    char password[128] = {0};

    // Parse JSON params for ssid and password
    int ret = json_parse_key_value(params, "ssid", ssid, sizeof(ssid));
    if (ret < 0) {
        snprintf(response, response_len, "{\"error\":\"missing ssid\"}");
        return ESP_ERR_INVALID_ARG;
    }

    ret = json_parse_key_value(params, "password", password, sizeof(password));
    if (ret < 0) {
        snprintf(response, response_len, "{\"error\":\"missing password\"}");
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = set_wifi_credentials(ssid, password);
    if (err != ESP_OK) {
        snprintf(response, response_len, "{\"error\":\"failed to save credentials\"}");
        return err;
    }

    snprintf(response, response_len,
            "{\"status\":\"wifi_credentials_set\",\"ssid\":\"%s\"}", ssid);
    return ESP_OK;
}

static esp_err_t cmd_set_mqtt(const char *command_id, const char *params,
                              char *response, size_t response_len)
{
    char url[256] = {0};
    char username[64] = {0};
    char password[128] = {0};

    int ret = json_parse_key_value(params, "url", url, sizeof(url));
    if (ret < 0) {
        snprintf(response, response_len, "{\"error\":\"missing url\"}");
        return ESP_ERR_INVALID_ARG;
    }

    json_parse_key_value(params, "username", username, sizeof(username));
    json_parse_key_value(params, "password", password, sizeof(password));

    esp_err_t err = set_mqtt_broker_url(url);
    if (err != ESP_OK) {
        snprintf(response, response_len, "{\"error\":\"failed to save mqtt url\"}");
        return err;
    }

    if (strlen(username) > 0) {
        set_mqtt_credentials(username, password);
    }

    snprintf(response, response_len,
            "{\"status\":\"mqtt_credentials_set\",\"url\":\"%s\"}", url);
    return ESP_OK;
}

static esp_err_t cmd_restart(const char *command_id, const char *params,
                             char *response, size_t response_len)
{
    (void)params;

    snprintf(response, response_len, "{\"status\":\"restarting\"}");

    // Give time for response to be sent
    vTaskDelay(pdMS_TO_TICKS(100));

    esp_restart();
    return ESP_OK; // Never reached
}

static esp_err_t cmd_get_sensors(const char *command_id, const char *params,
                                 char *response, size_t response_len)
{
    (void)params;

    // This would read from the sensor data queue in a real implementation
    snprintf(response, response_len,
            "{\"sensors\":[{\"name\":\"DHT11\",\"type\":\"temperature_humidity\"}]}");

    return ESP_OK;
}

static esp_err_t cmd_factory_reset(const char *command_id, const char *params,
                                   char *response, size_t response_len)
{
    (void)params;

    credentials_clear_nvs();
    nvs_clear_all();

    snprintf(response, response_len, "{\"status\":\"factory_reset_complete\"}");

    // Restart after factory reset
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();

    return ESP_OK; // Never reached
}
