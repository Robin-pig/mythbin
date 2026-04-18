#include "time_sync.h"
#include <esp_log.h>
#include <esp_sntp.h>
#include <lwip/apps/sntp.h>

static const char *TAG = "time_sync";

static bool s_synchronized = false;
static int64_t s_last_sync_time = 0;

static void time_sync_notification_cb(struct timeval *tv)
{
    ESP_LOGI(TAG, "NTP time synchronized: %lld", (long long)tv->tv_sec);
    s_synchronized = true;
    s_last_sync_time = tv->tv_sec;
}

esp_err_t time_sync_init(void)
{
    // Set timezone
    setenv("TZ", "UTC0", 1);
    tzset();

    // Initialize SNTP
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_setservername(1, "time.nist.gov");
    sntp_set_time_sync_notification_cb(time_sync_notification_cb);
    sntp_set_sync_mode(SNTP_SYNC_MODE_SMOOTH);

    // Start SNTP
    sntp_init();

    s_synchronized = false;

    ESP_LOGI(TAG, "Time sync initialized");
    return ESP_OK;
}

esp_err_t time_sync_get_time(struct tm *time_info)
{
    if (time_info == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    time_t now;
    int retry = 0;
    const int max_retry = 10;

    // Wait for time to be set
    while (sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET && retry < max_retry) {
        vTaskDelay(pdMS_TO_TICKS(500));
        retry++;
    }

    now = time(NULL);
    if (now < 946684800) { // 2000-01-01 00:00:00 UTC
        ESP_LOGW(TAG, "Time not yet synchronized");
        return ESP_ERR_TIMEOUT;
    }

    localtime_r(&now, time_info);

    return ESP_OK;
}

int64_t time_sync_get_timestamp(void)
{
    time_t now = time(NULL);
    return (int64_t)now;
}

bool time_sync_is_synchronized(void)
{
    return s_synchronized;
}

esp_err_t time_sync_force_sync(void)
{
    sntp_restart();
    ESP_LOGI(TAG, "NTP sync restarted");
    return ESP_OK;
}
