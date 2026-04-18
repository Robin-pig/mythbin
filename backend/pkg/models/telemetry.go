package models

import "time"

type Telemetry struct {
	ID              int64     `json:"id"`
	DeviceID        string    `json:"device_id"`
	RecordedAt      time.Time `json:"recorded_at"`
	Temperature     float64   `json:"temperature,omitempty"`
	Humidity        float64   `json:"humidity,omitempty"`
	BatteryLevel    int       `json:"battery_level,omitempty"`
	SignalStrength  int       `json:"signal_strength,omitempty"`
}

type TelemetryStats struct {
	DeviceID     string    `json:"device_id"`
	StartTime    time.Time `json:"start_time"`
	EndTime      time.Time `json:"end_time"`
	Count        int       `json:"count"`
	TempMin      float64   `json:"temp_min"`
	TempMax      float64   `json:"temp_max"`
	TempAvg      float64   `json:"temp_avg"`
	HumidityMin  float64   `json:"humidity_min"`
	HumidityMax  float64   `json:"humidity_max"`
	HumidityAvg  float64   `json:"humidity_avg"`
	BatteryMin   int       `json:"battery_min"`
	BatteryMax   int       `json:"battery_max"`
	BatteryAvg   float64   `json:"battery_avg"`
}

type TelemetryQuery struct {
	DeviceID string    `json:"device_id"`
	Start    time.Time `json:"start"`
	End      time.Time `json:"end"`
	Limit    int       `json:"limit"`
}
