package cache

import (
	"context"
	"encoding/json"
	"fmt"
	"time"

	"github.com/redis/go-redis/v9"
)

type RedisCache struct {
	client *redis.Client
}

type DeviceState struct {
	DeviceID    string    `json:"device_id"`
	IsOnline    bool      `json:"is_online"`
	LastSeenAt  time.Time `json:"last_seen_at"`
	StatusCode  int       `json:"status_code"`
	Temperature float64   `json:"temperature,omitempty"`
	Humidity    float64   `json:"humidity,omitempty"`
}

func NewRedisCache(ctx context.Context, redisURL string) (*RedisCache, error) {
	opt, err := redis.ParseURL(redisURL)
	if err != nil {
		return nil, fmt.Errorf("failed to parse redis URL: %w", err)
	}

	client := redis.NewClient(opt)

	if err := client.Ping(ctx).Err(); err != nil {
		return nil, fmt.Errorf("failed to connect to redis: %w", err)
	}

	return &RedisCache{client: client}, nil
}

func (r *RedisCache) Close() error {
	return r.client.Close()
}

func (r *RedisCache) Client() *redis.Client {
	return r.client
}

func (r *RedisCache) SetDeviceState(ctx context.Context, deviceID string, state *DeviceState) error {
	key := fmt.Sprintf("device:state:%s", deviceID)

	data, err := json.Marshal(state)
	if err != nil {
		return fmt.Errorf("failed to marshal device state: %w", err)
	}

	return r.client.Set(ctx, key, data, 60*time.Second).Err()
}

func (r *RedisCache) GetDeviceState(ctx context.Context, deviceID string) (*DeviceState, error) {
	key := fmt.Sprintf("device:state:%s", deviceID)

	data, err := r.client.Get(ctx, key).Bytes()
	if err != nil {
		if err == redis.Nil {
			return nil, nil
		}
		return nil, fmt.Errorf("failed to get device state: %w", err)
	}

	var state DeviceState
	if err := json.Unmarshal(data, &state); err != nil {
		return nil, fmt.Errorf("failed to unmarshal device state: %w", err)
	}

	return &state, nil
}

func (r *RedisCache) SetHeartbeat(ctx context.Context, deviceID string) error {
	key := fmt.Sprintf("device:heartbeat:%s", deviceID)
	return r.client.Set(ctx, key, time.Now().Unix(), 65*time.Second).Err()
}

func (r *RedisCache) GetLastHeartbeat(ctx context.Context, deviceID string) (time.Time, error) {
	key := fmt.Sprintf("device:heartbeat:%s", deviceID)

	ts, err := r.client.Get(ctx, key).Int64()
	if err != nil {
		if err == redis.Nil {
			return time.Time{}, nil
		}
		return time.Time{}, fmt.Errorf("failed to get last heartbeat: %w", err)
	}

	return time.Unix(ts, 0), nil
}

func (r *RedisCache) DeleteDeviceState(ctx context.Context, deviceID string) error {
	key := fmt.Sprintf("device:state:%s", deviceID)
	return r.client.Del(ctx, key).Err()
}
