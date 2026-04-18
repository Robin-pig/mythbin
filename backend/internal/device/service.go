package device

import (
	"context"
	"fmt"
	"time"

	"github.com/mythbin/iot-backend/internal/cache"
)

type DeviceService struct {
	repo  *DeviceRepository
	cache *cache.RedisCache
}

func NewDeviceService(repo *DeviceRepository, cache *cache.RedisCache) *DeviceService {
	return &DeviceService{
		repo:  repo,
		cache: cache,
	}
}

func (s *DeviceService) CreateDevice(ctx context.Context, req *CreateDeviceRequest) (*Device, error) {
	if req.DeviceID == "" {
		return nil, fmt.Errorf("device_id is required")
	}
	if req.DisplayName == "" {
		return nil, fmt.Errorf("display_name is required")
	}

	return s.repo.CreateDevice(ctx, req)
}

func (s *DeviceService) GetDevice(ctx context.Context, id string) (*Device, error) {
	device, err := s.repo.GetDevice(ctx, id)
	if err != nil {
		return nil, err
	}
	if device == nil {
		return nil, fmt.Errorf("device not found")
	}

	state, err := s.cache.GetDeviceState(ctx, device.DeviceID)
	if err == nil && state != nil {
		device.IsOnline = state.IsOnline
		device.StatusCode = state.StatusCode
	}

	return device, nil
}

func (s *DeviceService) GetAllDevices(ctx context.Context) ([]*Device, error) {
	devices, err := s.repo.GetAllDevices(ctx)
	if err != nil {
		return nil, err
	}

	for _, device := range devices {
		state, err := s.cache.GetDeviceState(ctx, device.DeviceID)
		if err == nil && state != nil {
			device.IsOnline = state.IsOnline
			device.StatusCode = state.StatusCode
		}
	}

	return devices, nil
}

func (s *DeviceService) UpdateDevice(ctx context.Context, id string, req *UpdateDeviceRequest) (*Device, error) {
	device, err := s.repo.UpdateDevice(ctx, id, req)
	if err != nil {
		return nil, err
	}
	if device == nil {
		return nil, fmt.Errorf("device not found")
	}

	return device, nil
}

func (s *DeviceService) DeleteDevice(ctx context.Context, id string) error {
	return s.repo.DeleteDevice(ctx, id)
}

func (s *DeviceService) SetDeviceOnline(ctx context.Context, deviceID string) error {
	return s.repo.SetDeviceOnline(ctx, deviceID)
}

func (s *DeviceService) SetDeviceOffline(ctx context.Context, deviceID string) error {
	return s.repo.SetDeviceOffline(ctx, deviceID)
}

func (s *DeviceService) UpdateLastSeen(ctx context.Context, deviceID string) error {
	if err := s.repo.UpdateLastSeen(ctx, deviceID); err != nil {
		return err
	}

	state := &cache.DeviceState{
		DeviceID:   deviceID,
		IsOnline:   true,
		LastSeenAt: time.Now(),
	}

	return s.cache.SetDeviceState(ctx, deviceID, state)
}
