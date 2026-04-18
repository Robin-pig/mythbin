#include "mqtt_client.h"
#include "mqtt_commands.h"
#include "json_helper.h"
#include "device_info.h"
#include "credentials.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "mqtt_client";

static esp_mqtt_client_handle_t s_mqtt_client = NULL;
static mqtt_status_t s_status = {
    .connected = false,
    .state = MQTT_STATE_DISCONNECTED,
    .reconnect_count = 0,
    .last_connected_time = 0,
    .last_published_time = 0
};

static char s_telemetry_topic[128];
static char s_status_topic[128];
static char s_heartbeat_topic[128];
static char s_commands_topic[128];
static char s_response_topic[128];

esp_err_t mqtt_client_init(void)
{
    const char *device_id = get_device_id();

    snprintf(s_telemetry_topic, sizeof(s_telemetry_topic), MQTT_TELEMETRY_TOPIC, device_id);
    snprintf(s_status_topic, sizeof(s_status_topic), MQTT_STATUS_TOPIC, device_id);
    snprintf(s_heartbeat_topic, sizeof(s_heartbeat_topic), MQTT_HEARTBEAT_TOPIC, device_id);
    snprintf(s_commands_topic, sizeof(s_commands_topic), MQTT_COMMANDS_TOPIC, device_id);
    snprintf(s_response_topic, sizeof(s_response_topic), MQTT_RESPONSE_TOPIC, device_id);

    ESP_LOGI(TAG, "MQTT topics initialized:");
    ESP_LOGI(TAG, "  Telemetry: %s", s_telemetry_topic);
    ESP_LOGI(TAG, "  Status: %s", s_status_topic);
    ESP_LOGI(TAG, "  Heartbeat: %s", s_heartbeat_topic);
    ESP_LOGI(TAG, "  Commands: %s", s_commands_topic);
    ESP_LOGI(TAG, "  Responses: %s", s_response_topic);

    return ESP_OK;
}

esp_err_t mqtt_client_start(void)
{
    if (s_mqtt_client != NULL) {
        ESP_LOGW(TAG, "MQTT client already started");
        return ESP_OK;
    }

    char mqtt_url[128];
    if (get_mqtt_broker_url(mqtt_url, sizeof(mqtt_url)) != ESP_OK) {
        strncpy(mqtt_url, CONFIG_MQTT_BROKER_URL, sizeof(mqtt_url) - 1);
    }

    char mqtt_username[64] = {0};
    char mqtt_password[64] = {0};
    get_mqtt_credentials(mqtt_username, sizeof(mqtt_username),
                        mqtt_password, sizeof(mqtt_password));

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = mqtt_url,
        .credentials.username = strlen(mqtt_username) > 0 ? mqtt_username : NULL,
        .credentials.authentication.password = strlen(mqtt_password) > 0 ? mqtt_password : NULL,
        .session.protocol_version = MQTT_PROTOCOL_V_5,
        .session.keepalive = 60,
        .task.stack_size = CONFIG_ESP_MQTT_TASK_STACK,
        .buffer.size = CONFIG_ESP_MQTT_BUFFER_SIZE,
    };

    ESP_LOGI(TAG, "Starting MQTT client with broker: %s", mqtt_url);

    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (s_mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        s_status.state = MQTT_STATE_ERROR;
        return ESP_FAIL;
    }

    esp_err_t ret = esp_mqtt_client_register_event(s_mqtt_client,
                                                     ESP_EVENT_ANY_ID,
                                                     mqtt_event_handler,
                                                     NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register MQTT event handler: %s", esp_err_to_name(ret));
        return ret;
    }

    s_status.state = MQTT_STATE_CONNECTING;
    ret = esp_mqtt_client_start(s_mqtt_client);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start MQTT client: %s", esp_err_to_name(ret));
        s_status.state = MQTT_STATE_ERROR;
        return ret;
    }

    ESP_LOGI(TAG, "MQTT client starting...");
    return ESP_OK;
}

esp_err_t mqtt_client_stop(void)
{
    if (s_mqtt_client == NULL) {
        return ESP_OK;
    }

    esp_err_t ret = esp_mqtt_client_stop(s_mqtt_client);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to stop MQTT client: %s", esp_err_to_name(ret));
    }

    ret = esp_mqtt_client_destroy(s_mqtt_client);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to destroy MQTT client: %s", esp_err_to_name(ret));
    }

    s_mqtt_client = NULL;
    s_status.state = MQTT_STATE_DISCONNECTED;
    s_status.connected = false;

    ESP_LOGI(TAG, "MQTT client stopped");
    return ESP_OK;
}

void mqtt_client_check_connection(void)
{
    if (s_mqtt_client == NULL || !s_status.connected) {
        // Attempt reconnection
        if (s_status.state != MQTT_STATE_CONNECTING) {
            s_status.state = MQTT_STATE_DISCONNECTED;
            mqtt_client_start();
        }
    }
}

esp_err_t mqtt_event_handler(void *handler_args, esp_event_base_t base,
                              int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        s_status.connected = true;
        s_status.state = MQTT_STATE_CONNECTED;
        s_status.reconnect_count = 0;
        s_status.last_connected_time = esp_timer_get_time() / 1000000; // seconds

        // Subscribe to commands topic
        int msg_id = esp_mqtt_client_subscribe(s_mqtt_client, s_commands_topic, MQTT_QOS_1);
        ESP_LOGI(TAG, "Subscribed to commands topic, msg_id=%d", msg_id);

        // Publish online status
        mqtt_client_publish_status("{\"state\":\"online\"}");

        // Set system event
        extern EventGroupHandle_t xSystemEventGroup;
        if (xSystemEventGroup) {
            xEventGroupSetBits(xSystemEventGroup, MQTT_CONNECTED_BIT);
        }
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        s_status.connected = false;
        s_status.state = MQTT_STATE_DISCONNECTED;

        extern EventGroupHandle_t xSystemEventGroup;
        if (xSystemEventGroup) {
            xEventGroupClearBits(xSystemEventGroup, MQTT_CONNECTED_BIT);
        }
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_PUBLISHED:
        ESP_LOGD(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        s_status.last_published_time = esp_timer_get_time() / 1000000;
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA: topic=%.*s", event->topic_len, event->topic);
        // Handle command
        mqtt_commands_handle(event->topic, event->topic_len,
                            event->data, event->data_len);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT_EVENT_ERROR");
        s_status.state = MQTT_STATE_ERROR;
        s_status.reconnect_count++;
        break;

    default:
        ESP_LOGD(TAG, "MQTT event: %d", event_id);
        break;
    }

    return ESP_OK;
}

esp_err_t mqtt_client_publish_telemetry(float temperature, float humidity)
{
    if (s_mqtt_client == NULL || !s_status.connected) {
        return ESP_ERR_INVALID_STATE;
    }

    char payload[256];
    int ret = json_build_telemetry(payload, sizeof(payload),
                                    temperature, humidity);
    if (ret < 0) {
        ESP_LOGE(TAG, "Failed to build telemetry JSON");
        return ESP_FAIL;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt_client, s_telemetry_topic,
                                          payload, 0, MQTT_QOS_1, 0);
    if (msg_id < 0) {
        ESP_LOGE(TAG, "Failed to publish telemetry");
        return ESP_FAIL;
    }

    ESP_LOGD(TAG, "Telemetry published: %s", payload);
    return ESP_OK;
}

esp_err_t mqtt_client_publish_status(const char *status)
{
    if (s_mqtt_client == NULL || !s_status.connected) {
        return ESP_ERR_INVALID_STATE;
    }

    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt_client, s_status_topic,
                                          status, 0, MQTT_QOS_0, 0);
    if (msg_id < 0) {
        return ESP_FAIL;
    }

    ESP_LOGD(TAG, "Status published: %s", status);
    return ESP_OK;
}

esp_err_t mqtt_client_publish_heartbeat(void)
{
    if (s_mqtt_client == NULL || !s_status.connected) {
        return ESP_ERR_INVALID_STATE;
    }

    char payload[256];
    int ret = json_build_heartbeat(payload, sizeof(payload));
    if (ret < 0) {
        ESP_LOGE(TAG, "Failed to build heartbeat JSON");
        return ESP_FAIL;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt_client, s_heartbeat_topic,
                                          payload, 0, MQTT_QOS_0, 0);
    if (msg_id < 0) {
        return ESP_FAIL;
    }

    ESP_LOGD(TAG, "Heartbeat published");
    return ESP_OK;
}

esp_err_t mqtt_client_publish_response(const char *command_id, const char *response)
{
    if (s_mqtt_client == NULL || !s_status.connected) {
        return ESP_ERR_INVALID_STATE;
    }

    if (command_id == NULL || response == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char payload[512];
    int ret = json_build_response(payload, sizeof(payload), command_id, response);
    if (ret < 0) {
        ESP_LOGE(TAG, "Failed to build response JSON");
        return ESP_FAIL;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt_client, s_response_topic,
                                          payload, 0, MQTT_QOS_1, 0);
    if (msg_id < 0) {
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Command response published for: %s", command_id);
    return ESP_OK;
}

esp_err_t mqtt_client_get_status(mqtt_status_t *status)
{
    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memcpy(status, &s_status, sizeof(mqtt_status_t));
    return ESP_OK;
}

bool mqtt_client_is_connected(void)
{
    return s_status.connected;
}
