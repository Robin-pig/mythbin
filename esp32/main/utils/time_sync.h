#ifndef TIME_SYNC_H
#define TIME_SYNC_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize time synchronization (NTP)
 * @return ESP_OK on success
 */
esp_err_t time_sync_init(void);

/**
 * @brief Get current time
 * @param time_info Pointer to store time info
 * @return ESP_OK on success
 */
esp_err_t time_sync_get_time(struct tm *time_info);

/**
 * @brief Get current Unix timestamp
 * @return Unix timestamp (seconds since epoch)
 */
int64_t time_sync_get_timestamp(void);

/**
 * @brief Check if time is synchronized
 * @return true if synchronized
 */
bool time_sync_is_synchronized(void);

/**
 * @brief Force NTP sync
 * @return ESP_OK on success
 */
esp_err_t time_sync_force_sync(void);

#ifdef __cplusplus
}
#endif

#endif // TIME_SYNC_H
