#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/event_groups.h>
#include <esp_system.h>
#include <esp_log.h>
#include <esp_err.h>
#include <nvs_flash.h>
#include <driver/gpio.h>
#include <driver/i2c.h>

// Component headers
#include "core/device_info.h"
#include "core/credentials.h"
#include "mqtt/mqtt_client.h"
#include "mqtt/mqtt_commands.h"
#include "sensors/dht11.h"
#include "sensors/sensor_reader.h"
#include "display/ssd1306.h"
#include "display/display_manager.h"
#include "network/wifi_manager.h"
#include "network/reconnect.h"
#include "storage/nvs_manager.h"
#include "utils/json_helper.h"
#include "utils/time_sync.h"

// Configuration
#define I2C_MASTER_SCL_IO           22
#define I2C_MASTER_SDA_IO           21
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          400000

#define DHT11_PIN                   CONFIG_DHT22_PIN

#define SENSOR_READ_INTERVAL_MS     30000
#define DISPLAY_UPDATE_INTERVAL_MS  1000
#define MQTT_PUBLISH_INTERVAL_MS    60000
#define WIFI_RECONNECT_DELAY_MS     5000

// Task priorities
#define TASK_PRIORITY_WIFI          (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_MQTT          (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_SENSOR        (tskIDLE_PRIORITY + 1)
#define TASK_PRIORITY_DISPLAY       (tskIDLE_PRIORITY + 1)

// Task stack sizes
#define TASK_STACK_SIZE_MEDIUM      (4096)
#define TASK_STACK_SIZE_LARGE       (6144)

// Event bits
#define WIFI_CONNECTED_BIT          BIT0
#define MQTT_CONNECTED_BIT          BIT1
#define SENSOR_DATA_READY_BIT       BIT2

// Queue sizes
#define SENSOR_QUEUE_SIZE           10

// Global handles
extern TaskHandle_t xWiFiReconnectTaskHandle;
extern TaskHandle_t xMqttTaskHandle;
extern TaskHandle_t xSensorReadTaskHandle;
extern TaskHandle_t xDisplayUpdateTaskHandle;

extern QueueHandle_t xSensorDataQueue;
extern EventGroupHandle_t xSystemEventGroup;

// Function declarations
esp_err_t initialize_system(void);
esp_err_t initialize_i2c(void);
esp_err_t initialize_nvs(void);
void create_tasks(void);

#endif // MAIN_H
