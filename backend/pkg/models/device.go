package models

import "time"

type DeviceDTO struct {
	ID              string                 `json:"id"`
	DeviceID        string                 `json:"device_id"`
	DisplayName     string                 `json:"display_name"`
	FirmwareVersion string                 `json:"firmware_version"`
	Location        string                 `json:"location"`
	IsOnline        bool                   `json:"is_online"`
	LastSeenAt      time.Time              `json:"last_seen_at"`
	RegisteredAt    time.Time              `json:"registered_at"`
	Tags            []string               `json:"tags"`
	StatusCode      int                    `json:"status_code"`
	Settings        map[string]interface{} `json:"settings"`
}

type CreateDeviceRequest struct {
	DeviceID        string                 `json:"device_id" binding:"required"`
	DisplayName     string                 `json:"display_name" binding:"required"`
	FirmwareVersion string                 `json:"firmware_version"`
	Location        string                 `json:"location"`
	Tags            []string               `json:"tags"`
	Settings        map[string]interface{} `json:"settings"`
}

type UpdateDeviceRequest struct {
	DisplayName     string                 `json:"display_name"`
	FirmwareVersion string                 `json:"firmware_version"`
	Location        string                 `json:"location"`
	Tags            []string               `json:"tags"`
	StatusCode      int                    `json:"status_code"`
	Settings        map[string]interface{} `json:"settings"`
}
