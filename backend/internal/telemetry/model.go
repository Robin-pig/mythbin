package telemetry

import (
	"time"
)

type Telemetry struct {
	ID             int64     `json:"id"`
	DeviceID       string    `json:"device_id"`
	RecordedAt     time.Time `json:"recorded_at"`
	Temperature    float64   `json:"temperature,omitempty"`
	Humidity       float64   `json:"humidity,omitempty"`
	BatteryLevel   int       `json:"battery_level,omitempty"`
	SignalStrength int       `json:"signal_strength,omitempty"`
}

type TelemetryStats struct {
	DeviceID    string    `json:"device_id"`
	StartTime   time.Time `json:"start_time"`
	EndTime     time.Time `json:"end_time"`
	Count       int       `json:"count"`
	TempMin     float64   `json:"temp_min"`
	TempMax     float64   `json:"temp_max"`
	TempAvg     float64   `json:"temp_avg"`
	HumidityMin float64   `json:"humidity_min"`
	HumidityMax float64   `json:"humidity_max"`
	HumidityAvg float64   `json:"humidity_avg"`
	BatteryMin  int       `json:"battery_min"`
	BatteryMax  int       `json:"battery_max"`
	BatteryAvg  float64   `json:"battery_avg"`
}

type SaveTelemetryRequest struct {
	DeviceID       string    `json:"device_id"`
	Temperature    float64   `json:"temperature"`
	Humidity       float64   `json:"humidity"`
	BatteryLevel   int       `json:"battery_level"`
	SignalStrength int       `json:"signal_strength"`
	RecordedAt     time.Time `json:"recorded_at"`
}
