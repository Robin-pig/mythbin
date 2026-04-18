#include "main.h"

static const char *TAG = "main";

// Global handles
TaskHandle_t xWiFiReconnectTaskHandle = NULL;
TaskHandle_t xMqttTaskHandle = NULL;
TaskHandle_t xSensorReadTaskHandle = NULL;
TaskHandle_t xDisplayUpdateTaskHandle = NULL;

QueueHandle_t xSensorDataQueue = NULL;
EventGroupHandle_t xSystemEventGroup = NULL;

// Sensor data structure for queue
typedef struct {
    float temperature;
    float humidity;
    uint64_t timestamp;
} sensor_data_t;

static void wifi_reconnect_task(void *pvParameters);
static void mqtt_task(void *pvParameters);
static void sensor_read_task(void *pvParameters);
static void display_update_task(void *pvParameters);

esp_err_t initialize_system(void)
{
    esp_err_t ret = ESP_OK;

    // Initialize NVS
    ret = initialize_nvs();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS initialization failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // Load credentials from NVS
    ret = credentials_load_from_nvs();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "No credentials found in NVS, using defaults");
    }

    // Initialize I2C
    ret = initialize_i2c();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway - display may fail but other functions continue
    }

    // Initialize WiFi
    ret = wifi_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway
    }

    // Initialize display
    ret = display_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Display initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway
    }

    // Initialize DHT11 sensor
    ret = dht11_init(DHT11_PIN);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "DHT11 initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway
    }

    // Initialize MQTT
    ret = mqtt_client_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MQTT initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway
    }

    // Initialize time sync
    ret = time_sync_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Time sync initialization failed: %s", esp_err_to_name(ret));
        // Continue anyway
    }

    return ESP_OK;
}

esp_err_t initialize_i2c(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t ret = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (ret != ESP_OK) {
        return ret;
    }

    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

esp_err_t initialize_nvs(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    return ret;
}

void create_tasks(void)
{
    BaseType_t ret;

    // Create event group
    xSystemEventGroup = xEventGroupCreate();
    if (xSystemEventGroup == NULL) {
        ESP_LOGE(TAG, "Failed to create event group");
        return;
    }

    // Create sensor data queue
    xSensorDataQueue = xQueueCreate(SENSOR_QUEUE_SIZE, sizeof(sensor_data_t));
    if (xSensorDataQueue == NULL) {
        ESP_LOGE(TAG, "Failed to create sensor data queue");
        return;
    }

    // Create WiFi reconnect task
    ret = xTaskCreatePinnedToCore(
        wifi_reconnect_task,
        "wifi_reconnect",
        TASK_STACK_SIZE_MEDIUM,
        NULL,
        TASK_PRIORITY_WIFI,
        &xWiFiReconnectTaskHandle,
        0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create WiFi reconnect task");
    }

    // Create MQTT task
    ret = xTaskCreatePinnedToCore(
        mqtt_task,
        "mqtt",
        TASK_STACK_SIZE_LARGE,
        NULL,
        TASK_PRIORITY_MQTT,
        &xMqttTaskHandle,
        0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create MQTT task");
    }

    // Create sensor read task
    ret = xTaskCreatePinnedToCore(
        sensor_read_task,
        "sensor_read",
        TASK_STACK_SIZE_MEDIUM,
        NULL,
        TASK_PRIORITY_SENSOR,
        &xSensorReadTaskHandle,
        1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sensor read task");
    }

    // Create display update task
    ret = xTaskCreatePinnedToCore(
        display_update_task,
        "display_update",
        TASK_STACK_SIZE_MEDIUM,
        NULL,
        TASK_PRIORITY_DISPLAY,
        &xDisplayUpdateTaskHandle,
        1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create display update task");
    }
}

static void wifi_reconnect_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "WiFi reconnect task started");

    while (1) {
        EventBits_t bits = xEventGroupGetBits(xSystemEventGroup);

        if (!(bits & WIFI_CONNECTED_BIT)) {
            ESP_LOGI(TAG, "WiFi not connected, attempting connection...");

            char ssid[32] = {0};
            char password[64] = {0};

            if (get_wifi_credentials(ssid, sizeof(ssid), password, sizeof(password)) == ESP_OK) {
                esp_err_t ret = wifi_manager_connect(ssid, password);
                if (ret != ESP_OK) {
                    ESP_LOGE(TAG, "WiFi connection failed: %s", esp_err_to_name(ret));
                }
            } else {
                ESP_LOGW(TAG, "Failed to get WiFi credentials");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(WIFI_RECONNECT_DELAY_MS));
    }
}

static void mqtt_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "MQTT task started");

    // Small delay to allow WiFi to connect first
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1) {
        EventBits_t bits = xEventGroupGetBits(xSystemEventGroup);

        if (bits & WIFI_CONNECTED_BIT) {
            if (!(bits & MQTT_CONNECTED_BIT)) {
                ESP_LOGI(TAG, "WiFi connected, starting MQTT client...");

                esp_err_t ret = mqtt_client_start();
                if (ret != ESP_OK) {
                    ESP_LOGE(TAG, "MQTT client start failed: %s", esp_err_to_name(ret));
                }
            }
        }

        // Check MQTT connection and reconnect if needed
        mqtt_client_check_connection();

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

static void sensor_read_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "Sensor read task started");

    sensor_data_t sensor_data;

    while (1) {
        float temperature = 0.0f;
        float humidity = 0.0f;

        esp_err_t ret = dht11_read(&temperature, &humidity);
        if (ret == ESP_OK) {
            sensor_data.temperature = temperature;
            sensor_data.humidity = humidity;
            sensor_data.timestamp = esp_timer_get_time() / 1000; // ms

            // Send to queue
            if (xQueueSend(xSensorDataQueue, &sensor_data, 0) != pdTRUE) {
                ESP_LOGW(TAG, "Sensor data queue full, dropping reading");
            }

            // Publish telemetry
            mqtt_client_publish_telemetry(temperature, humidity);

            // Set event bit
            xEventGroupSetBits(xSystemEventGroup, SENSOR_DATA_READY_BIT);

            ESP_LOGI(TAG, "Sensor: Temp=%.1f°C, Humid=%.1f%%", temperature, humidity);
        } else {
            ESP_LOGW(TAG, "DHT11 read failed: %s", esp_err_to_name(ret));
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_READ_INTERVAL_MS));
    }
}

static void display_update_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "Display update task started");

    display_state_t display_state = {
        .temperature = 0.0f,
        .humidity = 0.0f,
        .wifi_connected = false,
        .mqtt_connected = false,
        .error_message = NULL,
        .last_update = 0
    };

    sensor_data_t sensor_data;

    while (1) {
        EventBits_t bits = xEventGroupGetBits(xSystemEventGroup);

        display_state.wifi_connected = (bits & WIFI_CONNECTED_BIT) != 0;
        display_state.mqtt_connected = (bits & MQTT_CONNECTED_BIT) != 0;

        // Try to get latest sensor data
        if (xQueueReceive(xSensorDataQueue, &sensor_data, 0) == pdTRUE) {
            display_state.temperature = sensor_data.temperature;
            display_state.humidity = sensor_data.humidity;
            display_state.last_update = sensor_data.timestamp;
        }

        // Update display
        esp_err_t ret = display_manager_update(&display_state);
        if (ret != ESP_OK) {
            // Display error is non-blocking, just log
            ESP_LOGD(TAG, "Display update failed (non-critical): %s", esp_err_to_name(ret));
        }

        vTaskDelay(pdMS_TO_TICKS(DISPLAY_UPDATE_INTERVAL_MS));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== IoT Sensor Application Starting ===");
    ESP_LOGI(TAG, "Firmware version: 1.0.0");
    ESP_LOGI(TAG, "Device ID: %s", get_device_id());

    // Initialize all subsystems
    esp_err_t ret = initialize_system();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "System initialization failed: %s", esp_err_to_name(ret));
        ESP_LOGW(TAG, "Continuing with limited functionality...");
    }

    // Create all tasks
    create_tasks();

    ESP_LOGI(TAG, "All tasks created, entering monitoring loop...");

    // Monitoring loop - runs indefinitely
    uint32_t loop_count = 0;
    while (1) {
        loop_count++;
        EventBits_t bits = xEventGroupGetBits(xSystemEventGroup);

        ESP_LOGD(TAG, "Loop %lu: WiFi=%s, MQTT=%s, Sensor=%s",
                 loop_count,
                 (bits & WIFI_CONNECTED_BIT) ? "ON" : "OFF",
                 (bits & MQTT_CONNECTED_BIT) ? "ON" : "OFF",
                 (bits & SENSOR_DATA_READY_BIT) ? "RDY" : "---");

        // Sleep for 10 seconds
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
