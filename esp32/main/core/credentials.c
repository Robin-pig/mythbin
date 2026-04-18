#include "credentials.h"
#include "nvs_manager.h"
#include <esp_log.h>
#include <string.h>

static const char *TAG = "credentials";

static credentials_t s_credentials = {0};
static bool s_loaded = false;

esp_err_t credentials_init(void)
{
    return credentials_load_from_nvs();
}

esp_err_t get_wifi_credentials(char *ssid, size_t ssid_len,
                                char *password, size_t password_len)
{
    if (!s_loaded) {
        credentials_load_from_nvs();
    }

    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(ssid, s_credentials.wifi_ssid, ssid_len - 1);
    ssid[ssid_len - 1] = '\0';

    strncpy(password, s_credentials.wifi_password, password_len - 1);
    password[password_len - 1] = '\0';

    return ESP_OK;
}

esp_err_t set_wifi_credentials(const char *ssid, const char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(s_credentials.wifi_ssid, ssid, sizeof(s_credentials.wifi_ssid) - 1);
    s_credentials.wifi_ssid[sizeof(s_credentials.wifi_ssid) - 1] = '\0';

    strncpy(s_credentials.wifi_password, password, sizeof(s_credentials.wifi_password) - 1);
    s_credentials.wifi_password[sizeof(s_credentials.wifi_password) - 1] = '\0';

    ESP_LOGI(TAG, "WiFi credentials set (SSID: %s)", ssid);

    return credentials_save_to_nvs();
}

esp_err_t get_mqtt_broker_url(char *url, size_t len)
{
    if (!s_loaded) {
        credentials_load_from_nvs();
    }

    if (url == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(url, s_credentials.mqtt_broker_url, len - 1);
    url[len - 1] = '\0';

    return ESP_OK;
}

esp_err_t set_mqtt_broker_url(const char *url)
{
    if (url == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(s_credentials.mqtt_broker_url, url, sizeof(s_credentials.mqtt_broker_url) - 1);
    s_credentials.mqtt_broker_url[sizeof(s_credentials.mqtt_broker_url) - 1] = '\0';

    ESP_LOGI(TAG, "MQTT broker URL set: %s", url);

    return credentials_save_to_nvs();
}

esp_err_t get_mqtt_credentials(char *username, size_t username_len,
                                char *password, size_t password_len)
{
    if (!s_loaded) {
        credentials_load_from_nvs();
    }

    if (username == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(username, s_credentials.mqtt_username, username_len - 1);
    username[username_len - 1] = '\0';

    strncpy(password, s_credentials.mqtt_password, password_len - 1);
    password[password_len - 1] = '\0';

    return ESP_OK;
}

esp_err_t set_mqtt_credentials(const char *username, const char *password)
{
    if (username == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(s_credentials.mqtt_username, username, sizeof(s_credentials.mqtt_username) - 1);
    s_credentials.mqtt_username[sizeof(s_credentials.mqtt_username) - 1] = '\0';

    strncpy(s_credentials.mqtt_password, password, sizeof(s_credentials.mqtt_password) - 1);
    s_credentials.mqtt_password[sizeof(s_credentials.mqtt_password) - 1] = '\0';

    ESP_LOGI(TAG, "MQTT credentials set");

    return credentials_save_to_nvs();
}

esp_err_t credentials_load_from_nvs(void)
{
    esp_err_t ret;

    // Try to load WiFi SSID
    ret = nvs_get_string("wifi_ssid", s_credentials.wifi_ssid,
                         sizeof(s_credentials.wifi_ssid));
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Failed to load WiFi SSID: %s", esp_err_to_name(ret));
    }

    // Try to load WiFi password
    ret = nvs_get_string("wifi_pass", s_credentials.wifi_password,
                         sizeof(s_credentials.wifi_password));
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Failed to load WiFi password: %s", esp_err_to_name(ret));
    }

    // Try to load MQTT broker URL
    ret = nvs_get_string("mqtt_url", s_credentials.mqtt_broker_url,
                         sizeof(s_credentials.mqtt_broker_url));
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Failed to load MQTT URL: %s", esp_err_to_name(ret));
    }

    // Try to load MQTT username
    ret = nvs_get_string("mqtt_user", s_credentials.mqtt_username,
                         sizeof(s_credentials.mqtt_username));
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Failed to load MQTT username: %s", esp_err_to_name(ret));
    }

    // Try to load MQTT password
    ret = nvs_get_string("mqtt_pass", s_credentials.mqtt_password,
                         sizeof(s_credentials.mqtt_password));
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Failed to load MQTT password: %s", esp_err_to_name(ret));
    }

    // If nothing was loaded, use defaults from sdkconfig
    if (s_credentials.wifi_ssid[0] == '\0') {
        strncpy(s_credentials.wifi_ssid, CONFIG_WIFI_SSID,
                sizeof(s_credentials.wifi_ssid) - 1);
    }

    if (s_credentials.wifi_password[0] == '\0') {
        strncpy(s_credentials.wifi_password, CONFIG_WIFI_PASSWORD,
                sizeof(s_credentials.wifi_password) - 1);
    }

    if (s_credentials.mqtt_broker_url[0] == '\0') {
        strncpy(s_credentials.mqtt_broker_url, CONFIG_MQTT_BROKER_URL,
                sizeof(s_credentials.mqtt_broker_url) - 1);
    }

    s_loaded = true;

    ESP_LOGI(TAG, "Credentials loaded from NVS (or defaults applied)");
    return ESP_OK;
}

esp_err_t credentials_save_to_nvs(void)
{
    esp_err_t ret;

    ret = nvs_set_string("wifi_ssid", s_credentials.wifi_ssid);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save WiFi SSID: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_set_string("wifi_pass", s_credentials.wifi_password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save WiFi password: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_set_string("mqtt_url", s_credentials.mqtt_broker_url);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save MQTT URL: %s", esp_err_to_name(ret));
        return ret;
    }

    if (s_credentials.mqtt_username[0] != '\0') {
        ret = nvs_set_string("mqtt_user", s_credentials.mqtt_username);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save MQTT username: %s", esp_err_to_name(ret));
            return ret;
        }
    }

    if (s_credentials.mqtt_password[0] != '\0') {
        ret = nvs_set_string("mqtt_pass", s_credentials.mqtt_password);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save MQTT password: %s", esp_err_to_name(ret));
            return ret;
        }
    }

    ret = nvs_commit();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Credentials saved to NVS");
    return ESP_OK;
}

esp_err_t credentials_clear_nvs(void)
{
    esp_err_t ret;

    ret = nvs_erase_key("wifi_ssid");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to erase WiFi SSID: %s", esp_err_to_name(ret));
    }

    ret = nvs_erase_key("wifi_pass");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to erase WiFi password: %s", esp_err_to_name(ret));
    }

    ret = nvs_erase_key("mqtt_url");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to erase MQTT URL: %s", esp_err_to_name(ret));
    }

    ret = nvs_erase_key("mqtt_user");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to erase MQTT username: %s", esp_err_to_name(ret));
    }

    ret = nvs_erase_key("mqtt_pass");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to erase MQTT password: %s", esp_err_to_name(ret));
    }

    memset(&s_credentials, 0, sizeof(s_credentials));
    s_loaded = false;

    ESP_LOGI(TAG, "Credentials cleared from NVS");
    return ESP_OK;
}
