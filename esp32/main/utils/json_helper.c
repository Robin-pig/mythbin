#include "json_helper.h"
#include "device_info.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <stdio.h>
#include <string.h>

static const char *TAG = "json_helper";

int json_build_telemetry(char *buffer, size_t len, float temperature, float humidity)
{
    if (buffer == NULL || len == 0) {
        return -1;
    }

    const char *device_id = get_device_id();
    uint64_t timestamp_ms = esp_timer_get_time() / 1000;

    int written = snprintf(buffer, len,
        "{\"device_id\":\"%s\",\"timestamp\":%llu,\"temperature\":%.1f,\"humidity\":%.1f}",
        device_id,
        (unsigned long long)timestamp_ms,
        temperature,
        humidity);

    return (written > 0 && (size_t)written < len) ? written : -1;
}

int json_build_heartbeat(char *buffer, size_t len)
{
    if (buffer == NULL || len == 0) {
        return -1;
    }

    const char *device_id = get_device_id();
    uint64_t uptime_sec = esp_timer_get_time() / 1000000;
    int8_t rssi = 0;

    // Get WiFi RSSI if available
    extern int8_t wifi_manager_get_rssi(void);
    rssi = wifi_manager_get_rssi();

    int written = snprintf(buffer, len,
        "{\"device_id\":\"%s\",\"timestamp\":%llu,\"uptime\":%llu,\"rssi\":%d}",
        device_id,
        (unsigned long long)(esp_timer_get_time() / 1000000),
        (unsigned long long)uptime_sec,
        rssi);

    return (written > 0 && (size_t)written < len) ? written : -1;
}

int json_build_response(char *buffer, size_t len, const char *command_id, const char *response)
{
    if (buffer == NULL || len == 0 || command_id == NULL || response == NULL) {
        return -1;
    }

    int written = snprintf(buffer, len,
        "{\"command_id\":\"%s\",\"response\":%s,\"timestamp\":%llu}",
        command_id,
        response,
        (unsigned long long)(esp_timer_get_time() / 1000000));

    return (written > 0 && (size_t)written < len) ? written : -1;
}

int json_parse_command(const char *data, size_t data_len,
                       char *command, size_t command_len,
                       char *command_id, size_t command_id_len,
                       char *params, size_t params_len)
{
    if (data == NULL || data_len == 0) {
        return -1;
    }

    // Simple JSON parsing - look for "command": "value" pattern
    const char *cmd_start = strstr(data, "\"command\"");
    const char *id_start = strstr(data, "\"command_id\"");
    const char *params_start = strstr(data, "\"params\"");

    if (cmd_start == NULL) {
        ESP_LOGW(TAG, "No 'command' key found");
        return -1;
    }

    // Extract command value
    if (command != NULL && command_len > 0) {
        const char *colon = strchr(cmd_start, ':');
        if (colon) {
            const char *quote = strchr(colon, '\"');
            if (quote) {
                quote++; // Skip opening quote
                const char *end_quote = strchr(quote, '\"');
                if (end_quote && (size_t)(end_quote - quote) < command_len) {
                    size_t copy_len = end_quote - quote;
                    memcpy(command, quote, copy_len);
                    command[copy_len] = '\0';
                }
            }
        }
    }

    // Extract command_id value
    if (command_id != NULL && command_id_len > 0 && id_start) {
        const char *colon = strchr(id_start, ':');
        if (colon) {
            const char *quote = strchr(colon, '\"');
            if (quote) {
                quote++;
                const char *end_quote = strchr(quote, '\"');
                if (end_quote && (size_t)(end_quote - quote) < command_id_len) {
                    size_t copy_len = end_quote - quote;
                    memcpy(command_id, quote, copy_len);
                    command_id[copy_len] = '\0';
                }
            }
        }
    }

    // Extract params value
    if (params != NULL && params_len > 0 && params_start) {
        const char *colon = strchr(params_start, ':');
        if (colon) {
            const char *bracket_start = strchr(colon, '{');
            const char *bracket_end = strrchr(data, '}');
            if (bracket_start && bracket_end && bracket_end > bracket_start) {
                size_t copy_len = bracket_end - bracket_start + 1;
                if (copy_len >= params_len) {
                    copy_len = params_len - 1;
                }
                memcpy(params, bracket_start, copy_len);
                params[copy_len] = '\0';
            }
        }
    }

    return (int)data_len;
}

int json_parse_key_value(const char *params, const char *key, char *value, size_t value_len)
{
    if (params == NULL || key == NULL || value == NULL || value_len == 0) {
        return -1;
    }

    char search_key[64];
    snprintf(search_key, sizeof(search_key), "\"%s\"", key);

    const char *key_pos = strstr(params, search_key);
    if (key_pos == NULL) {
        return -1;
    }

    const char *colon = strchr(key_pos, ':');
    if (colon == NULL) {
        return -1;
    }

    colon++; // Skip colon

    // Skip whitespace
    while (*colon == ' ' || *colon == '\t') {
        colon++;
    }

    if (*colon == '"') {
        // String value
        colon++; // Skip opening quote
        const char *end_quote = strchr(colon, '"');
        if (end_quote == NULL) {
            return -1;
        }
        size_t copy_len = end_quote - colon;
        if (copy_len >= value_len) {
            copy_len = value_len - 1;
        }
        memcpy(value, colon, copy_len);
        value[copy_len] = '\0';
        return (int)copy_len;
    } else {
        // Number or boolean
        const char *end = colon;
        while (*end && *end != ',' && *end != '}' && *end != ' ' && *end != '\n') {
            end++;
        }
        size_t copy_len = end - colon;
        if (copy_len >= value_len) {
            copy_len = value_len - 1;
        }
        memcpy(value, colon, copy_len);
        value[copy_len] = '\0';
        return (int)copy_len;
    }
}

esp_err_t json_get_string(const char *json, const char *key, char *value, size_t value_len)
{
    if (json == NULL || key == NULL || value == NULL || value_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    char search_key[64];
    snprintf(search_key, sizeof(search_key), "\"%s\"", key);

    const char *key_pos = strstr(json, search_key);
    if (key_pos == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    const char *colon = strchr(key_pos, ':');
    if (colon == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    colon++;
    while (*colon == ' ' || *colon == '\t') colon++;

    if (*colon != '"') {
        return ESP_ERR_NOT_FOUND;
    }

    colon++;
    const char *end_quote = strchr(colon, '"');
    if (end_quote == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    size_t copy_len = end_quote - colon;
    if (copy_len >= value_len) {
        copy_len = value_len - 1;
    }
    memcpy(value, colon, copy_len);
    value[copy_len] = '\0';

    return ESP_OK;
}

esp_err_t json_get_number(const char *json, const char *key, double *value)
{
    if (json == NULL || key == NULL || value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char search_key[64];
    snprintf(search_key, sizeof(search_key), "\"%s\"", key);

    const char *key_pos = strstr(json, search_key);
    if (key_pos == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    const char *colon = strchr(key_pos, ':');
    if (colon == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    colon++;
    while (*colon == ' ' || *colon == '\t') colon++;

    *value = atof(colon);
    return ESP_OK;
}
