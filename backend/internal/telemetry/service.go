package telemetry

import (
	"context"
	"fmt"
	"time"
)

type TelemetryService struct {
	repo *TelemetryRepository
}

func NewTelemetryService(repo *TelemetryRepository) *TelemetryService {
	return &TelemetryService{repo: repo}
}

func (s *TelemetryService) SaveTelemetry(ctx context.Context, req *SaveTelemetryRequest) (*Telemetry, error) {
	if req.DeviceID == "" {
		return nil, fmt.Errorf("device_id is required")
	}

	return s.repo.SaveTelemetry(ctx, req)
}

func (s *TelemetryService) GetLatestTelemetry(ctx context.Context, deviceID string, limit int) ([]*Telemetry, error) {
	if deviceID == "" {
		return nil, fmt.Errorf("device_id is required")
	}

	return s.repo.GetLatestTelemetry(ctx, deviceID, limit)
}

func (s *TelemetryService) GetTelemetryStats(ctx context.Context, deviceID string, start, end time.Time) (*TelemetryStats, error) {
	if deviceID == "" {
		return nil, fmt.Errorf("device_id is required")
	}

	if end.IsZero() {
		end = time.Now()
	}
	if start.IsZero() {
		start = end.Add(-24 * time.Hour)
	}

	return s.repo.GetTelemetryStats(ctx, deviceID, start, end)
}

func (s *TelemetryService) GetTelemetryInRange(ctx context.Context, deviceID string, start, end time.Time, limit int) ([]*Telemetry, error) {
	if deviceID == "" {
		return nil, fmt.Errorf("device_id is required")
	}

	if end.IsZero() {
		end = time.Now()
	}
	if start.IsZero() {
		start = end.Add(-24 * time.Hour)
	}

	return s.repo.GetTelemetryInRange(ctx, deviceID, start, end, limit)
}
