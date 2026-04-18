package telemetry

import (
	"context"
	"fmt"
	"time"

	"github.com/jackc/pgx/v5/pgxpool"
)

type TelemetryRepository struct {
	pool *pgxpool.Pool
}

func NewTelemetryRepository(pool *pgxpool.Pool) *TelemetryRepository {
	return &TelemetryRepository{pool: pool}
}

func (r *TelemetryRepository) SaveTelemetry(ctx context.Context, req *SaveTelemetryRequest) (*Telemetry, error) {
	recordedAt := req.RecordedAt
	if recordedAt.IsZero() {
		recordedAt = time.Now()
	}

	var telemetry Telemetry
	err := r.pool.QueryRow(ctx, `
		INSERT INTO telemetry (device_id, recorded_at, temperature, humidity, battery_level, signal_strength)
		VALUES ($1, $2, $3, $4, $5, $6)
		RETURNING id, device_id, recorded_at, temperature, humidity, battery_level, signal_strength
	`, req.DeviceID, recordedAt, req.Temperature, req.Humidity, req.BatteryLevel, req.SignalStrength).Scan(
		&telemetry.ID,
		&telemetry.DeviceID,
		&telemetry.RecordedAt,
		&telemetry.Temperature,
		&telemetry.Humidity,
		&telemetry.BatteryLevel,
		&telemetry.SignalStrength,
	)
	if err != nil {
		return nil, fmt.Errorf("failed to save telemetry: %w", err)
	}

	return &telemetry, nil
}

func (r *TelemetryRepository) GetLatestTelemetry(ctx context.Context, deviceID string, limit int) ([]*Telemetry, error) {
	if limit <= 0 {
		limit = 100
	}

	rows, err := r.pool.Query(ctx, `
		SELECT id, device_id, recorded_at, temperature, humidity, battery_level, signal_strength
		FROM telemetry
		WHERE device_id = $1
		ORDER BY recorded_at DESC
		LIMIT $2
	`, deviceID, limit)
	if err != nil {
		return nil, fmt.Errorf("failed to query telemetry: %w", err)
	}
	defer rows.Close()

	var telemetries []*Telemetry
	for rows.Next() {
		var t Telemetry
		err := rows.Scan(
			&t.ID,
			&t.DeviceID,
			&t.RecordedAt,
			&t.Temperature,
			&t.Humidity,
			&t.BatteryLevel,
			&t.SignalStrength,
		)
		if err != nil {
			return nil, fmt.Errorf("failed to scan telemetry: %w", err)
		}
		telemetries = append(telemetries, &t)
	}

	return telemetries, nil
}

func (r *TelemetryRepository) GetTelemetryStats(ctx context.Context, deviceID string, start, end time.Time) (*TelemetryStats, error) {
	stats := &TelemetryStats{
		DeviceID:  deviceID,
		StartTime: start,
		EndTime:   end,
	}

	err := r.pool.QueryRow(ctx, `
		SELECT
			COUNT(*) as count,
			MIN(temperature) as temp_min,
			MAX(temperature) as temp_max,
			AVG(temperature) as temp_avg,
			MIN(humidity) as humidity_min,
			MAX(humidity) as humidity_max,
			AVG(humidity) as humidity_avg,
			MIN(battery_level) as battery_min,
			MAX(battery_level) as battery_max,
			AVG(battery_level) as battery_avg
		FROM telemetry
		WHERE device_id = $1
			AND recorded_at >= $2
			AND recorded_at <= $3
	`, deviceID, start, end).Scan(
		&stats.Count,
		&stats.TempMin,
		&stats.TempMax,
		&stats.TempAvg,
		&stats.HumidityMin,
		&stats.HumidityMax,
		&stats.HumidityAvg,
		&stats.BatteryMin,
		&stats.BatteryMax,
		&stats.BatteryAvg,
	)
	if err != nil {
		return nil, fmt.Errorf("failed to get telemetry stats: %w", err)
	}

	return stats, nil
}

func (r *TelemetryRepository) GetTelemetryInRange(ctx context.Context, deviceID string, start, end time.Time, limit int) ([]*Telemetry, error) {
	if limit <= 0 {
		limit = 1000
	}

	rows, err := r.pool.Query(ctx, `
		SELECT id, device_id, recorded_at, temperature, humidity, battery_level, signal_strength
		FROM telemetry
		WHERE device_id = $1
			AND recorded_at >= $2
			AND recorded_at <= $3
		ORDER BY recorded_at DESC
		LIMIT $4
	`, deviceID, start, end, limit)
	if err != nil {
		return nil, fmt.Errorf("failed to query telemetry: %w", err)
	}
	defer rows.Close()

	var telemetries []*Telemetry
	for rows.Next() {
		var t Telemetry
		err := rows.Scan(
			&t.ID,
			&t.DeviceID,
			&t.RecordedAt,
			&t.Temperature,
			&t.Humidity,
			&t.BatteryLevel,
			&t.SignalStrength,
		)
		if err != nil {
			return nil, fmt.Errorf("failed to scan telemetry: %w", err)
		}
		telemetries = append(telemetries, &t)
	}

	return telemetries, nil
}
