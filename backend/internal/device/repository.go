package device

import (
	"context"
	"encoding/json"
	"fmt"
	"time"

	"github.com/jackc/pgx/v5"
	"github.com/jackc/pgx/v5/pgxpool"
)

type DeviceRepository struct {
	pool *pgxpool.Pool
}

func NewDeviceRepository(pool *pgxpool.Pool) *DeviceRepository {
	return &DeviceRepository{pool: pool}
}

func (r *DeviceRepository) CreateDevice(ctx context.Context, req *CreateDeviceRequest) (*Device, error) {
	tags := req.Tags
	if tags == nil {
		tags = []string{}
	}

	settings := req.Settings
	if settings == nil {
		settings = map[string]interface{}{}
	}

	settingsJSON, err := json.Marshal(settings)
	if err != nil {
		return nil, fmt.Errorf("failed to marshal settings: %w", err)
	}

	tagsJSON, err := json.Marshal(tags)
	if err != nil {
		return nil, fmt.Errorf("failed to marshal tags: %w", err)
	}

	var device Device
	err = r.pool.QueryRow(ctx, `
		INSERT INTO devices (device_id, display_name, firmware_version, location, tags, settings)
		VALUES ($1, $2, $3, $4, $5, $6)
		RETURNING id, device_id, display_name, firmware_version, location, is_online, registered_at, last_seen_at, status_code, settings
	`, req.DeviceID, req.DisplayName, req.FirmwareVersion, req.Location, tagsJSON, settingsJSON).Scan(
		&device.ID,
		&device.DeviceID,
		&device.DisplayName,
		&device.FirmwareVersion,
		&device.Location,
		&device.IsOnline,
		&device.RegisteredAt,
		&device.LastSeenAt,
		&device.StatusCode,
		&settingsJSON,
	)
	if err != nil {
		return nil, fmt.Errorf("failed to create device: %w", err)
	}

	json.Unmarshal(settingsJSON, &device.Settings)
	device.Tags = tags

	return &device, nil
}

func (r *DeviceRepository) GetDevice(ctx context.Context, id string) (*Device, error) {
	var device Device
	var settingsJSON, tagsJSON []byte

	err := r.pool.QueryRow(ctx, `
		SELECT id, device_id, display_name, firmware_version, location, is_online, registered_at, last_seen_at, status_code, settings, tags
		FROM devices WHERE id = $1 OR device_id = $1
	`, id).Scan(
		&device.ID,
		&device.DeviceID,
		&device.DisplayName,
		&device.FirmwareVersion,
		&device.Location,
		&device.IsOnline,
		&device.RegisteredAt,
		&device.LastSeenAt,
		&device.StatusCode,
		&settingsJSON,
		&tagsJSON,
	)
	if err != nil {
		if err == pgx.ErrNoRows {
			return nil, nil
		}
		return nil, fmt.Errorf("failed to get device: %w", err)
	}

	json.Unmarshal(settingsJSON, &device.Settings)
	json.Unmarshal(tagsJSON, &device.Tags)

	return &device, nil
}

func (r *DeviceRepository) GetAllDevices(ctx context.Context) ([]*Device, error) {
	rows, err := r.pool.Query(ctx, `
		SELECT id, device_id, display_name, firmware_version, location, is_online, registered_at, last_seen_at, status_code, settings, tags
		FROM devices
		ORDER BY registered_at DESC
	`)
	if err != nil {
		return nil, fmt.Errorf("failed to query devices: %w", err)
	}
	defer rows.Close()

	var devices []*Device
	for rows.Next() {
		var device Device
		var settingsJSON, tagsJSON []byte

		err := rows.Scan(
			&device.ID,
			&device.DeviceID,
			&device.DisplayName,
			&device.FirmwareVersion,
			&device.Location,
			&device.IsOnline,
			&device.RegisteredAt,
			&device.LastSeenAt,
			&device.StatusCode,
			&settingsJSON,
			&tagsJSON,
		)
		if err != nil {
			return nil, fmt.Errorf("failed to scan device: %w", err)
		}

		json.Unmarshal(settingsJSON, &device.Settings)
		json.Unmarshal(tagsJSON, &device.Tags)

		devices = append(devices, &device)
	}

	return devices, nil
}

func (r *DeviceRepository) UpdateDevice(ctx context.Context, id string, req *UpdateDeviceRequest) (*Device, error) {
	tags := req.Tags
	if tags == nil {
		tags = []string{}
	}

	settings := req.Settings
	if settings == nil {
		settings = map[string]interface{}{}
	}

	settingsJSON, err := json.Marshal(settings)
	if err != nil {
		return nil, fmt.Errorf("failed to marshal settings: %w", err)
	}

	tagsJSON, err := json.Marshal(tags)
	if err != nil {
		return nil, fmt.Errorf("failed to marshal tags: %w", err)
	}

	var device Device
	err = r.pool.QueryRow(ctx, `
		UPDATE devices
		SET display_name = COALESCE(NULLIF($2, ''), display_name),
		    firmware_version = COALESCE(NULLIF($3, ''), firmware_version),
		    location = COALESCE(NULLIF($4, ''), location),
		    tags = $5,
		    status_code = CASE WHEN $6 >= 0 THEN $6 ELSE status_code END,
		    settings = $7
		WHERE id = $1 OR device_id = $1
		RETURNING id, device_id, display_name, firmware_version, location, is_online, registered_at, last_seen_at, status_code, settings, tags
	`, id, req.DisplayName, req.FirmwareVersion, req.Location, tagsJSON, req.StatusCode, settingsJSON).Scan(
		&device.ID,
		&device.DeviceID,
		&device.DisplayName,
		&device.FirmwareVersion,
		&device.Location,
		&device.IsOnline,
		&device.RegisteredAt,
		&device.LastSeenAt,
		&device.StatusCode,
		&settingsJSON,
		&tagsJSON,
	)
	if err != nil {
		if err == pgx.ErrNoRows {
			return nil, nil
		}
		return nil, fmt.Errorf("failed to update device: %w", err)
	}

	json.Unmarshal(settingsJSON, &device.Settings)
	device.Tags = tags

	return &device, nil
}

func (r *DeviceRepository) SetDeviceOnline(ctx context.Context, deviceID string) error {
	_, err := r.pool.Exec(ctx, `
		UPDATE devices
		SET is_online = true, last_seen_at = $2
		WHERE device_id = $1
	`, deviceID, time.Now())
	if err != nil {
		return fmt.Errorf("failed to set device online: %w", err)
	}
	return nil
}

func (r *DeviceRepository) SetDeviceOffline(ctx context.Context, deviceID string) error {
	_, err := r.pool.Exec(ctx, `
		UPDATE devices
		SET is_online = false
		WHERE device_id = $1
	`, deviceID)
	if err != nil {
		return fmt.Errorf("failed to set device offline: %w", err)
	}
	return nil
}

func (r *DeviceRepository) DeleteDevice(ctx context.Context, id string) error {
	result, err := r.pool.Exec(ctx, `
		DELETE FROM devices WHERE id = $1 OR device_id = $1
	`, id)
	if err != nil {
		return fmt.Errorf("failed to delete device: %w", err)
	}

	if result.RowsAffected() == 0 {
		return fmt.Errorf("device not found")
	}

	return nil
}

func (r *DeviceRepository) UpdateLastSeen(ctx context.Context, deviceID string) error {
	_, err := r.pool.Exec(ctx, `
		UPDATE devices
		SET last_seen_at = $2, is_online = true
		WHERE device_id = $1
	`, deviceID, time.Now())
	if err != nil {
		return fmt.Errorf("failed to update last seen: %w", err)
	}
	return nil
}
