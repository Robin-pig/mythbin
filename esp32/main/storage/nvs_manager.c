#include "nvs_manager.h"
#include <esp_log.h>
#include <nvs_flash.h>
#include <nvs.h>

static const char *TAG = "nvs_manager";

static nvs_handle_t s_nvs_handle = 0;
static bool s_initialized = false;

esp_err_t nvs_manager_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(ret));
        return ret;
    }

    s_initialized = true;
    ESP_LOGI(TAG, "NVS manager initialized");
    return ESP_OK;
}

esp_err_t nvs_get_string(const char *key, char *value, size_t len)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL || value == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t required_len = len;
    esp_err_t ret = nvs_get_str(s_nvs_handle, key, value, &required_len);
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "NVS get string failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_set_string(const char *key, const char *value)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL || value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = nvs_set_str(s_nvs_handle, key, value);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS set string failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_get_int(const char *key, int32_t *value)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL || value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = nvs_get_i32(s_nvs_handle, key, value);
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "NVS get int failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_set_int(const char *key, int32_t value)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = nvs_set_i32(s_nvs_handle, key, value);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS set int failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_get_blob(const char *key, void *value, size_t len, size_t *actual_len)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL || value == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t required_len = len;
    esp_err_t ret = nvs_get_blob(s_nvs_handle, key, value, &required_len);
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "NVS get blob failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    if (actual_len != NULL) {
        *actual_len = required_len;
    }

    return ret;
}

esp_err_t nvs_set_blob(const char *key, const void *value, size_t len)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL || value == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = nvs_set_blob(s_nvs_handle, key, value, len);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS set blob failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_erase_key(const char *key)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (key == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = nvs_erase_key(s_nvs_handle, key);
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "NVS erase key failed for key '%s': %s", key, esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_commit(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = nvs_commit(s_nvs_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS commit failed: %s", esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvs_clear_all(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = nvs_erase_all(s_nvs_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS clear all failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_commit();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS commit after clear failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "NVS cleared all keys");
    return ESP_OK;
}
