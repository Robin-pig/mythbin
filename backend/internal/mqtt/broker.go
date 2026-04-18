package mqtt

import (
	"context"
	"encoding/json"
	"fmt"
	"log"
	"strings"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/mythbin/iot-backend/internal/cache"
	"github.com/mythbin/iot-backend/internal/device"
	"github.com/mythbin/iot-backend/internal/telemetry"
)

type Broker struct {
	client           mqtt.Client
	deviceService    *device.DeviceService
	telemetryService *telemetry.TelemetryService
	cache            *cache.RedisCache
	topicHandlers    map[string]mqtt.MessageHandler
}

type TelemetryMessage struct {
	DeviceID       string    `json:"device_id"`
	Temperature    float64   `json:"temperature"`
	Humidity       float64   `json:"humidity"`
	BatteryLevel   int       `json:"battery_level"`
	SignalStrength int       `json:"signal_strength"`
	Timestamp      time.Time `json:"timestamp"`
}

type HeartbeatMessage struct {
	DeviceID  string    `json:"device_id"`
	Timestamp time.Time `json:"timestamp"`
}

type StatusMessage struct {
	DeviceID   string `json:"device_id"`
	StatusCode int    `json:"status_code"`
	Message    string `json:"message"`
}

func NewBroker(
	deviceService *device.DeviceService,
	telemetryService *telemetry.TelemetryService,
	cache *cache.RedisCache,
) *Broker {
	return &Broker{
		deviceService:    deviceService,
		telemetryService: telemetryService,
		cache:            cache,
		topicHandlers:    make(map[string]mqtt.MessageHandler),
	}
}

func (b *Broker) Connect(ctx context.Context, brokerURL string) error {
	opts := mqtt.NewClientOptions().
		AddBroker(brokerURL).
		SetClientID(fmt.Sprintf("iot-backend-%d", time.Now().Unix())).
		SetAutoReconnect(true).
		SetConnectRetry(true).
		SetConnectRetryInterval(5 * time.Second).
		SetKeepAlive(30 * time.Second).
		SetCleanSession(false)

	opts.SetDefaultPublishHandler(b.defaultHandler)
	opts.SetOnConnectHandler(b.onConnect)
	opts.SetConnectionLostHandler(b.connectionLostHandler)

	client := mqtt.NewClient(opts)

	token := client.Connect()
	if token.Wait() && token.Error() != nil {
		return fmt.Errorf("failed to connect to MQTT broker: %w", token.Error())
	}

	b.client = client

	return nil
}

func (b *Broker) onConnect(client mqtt.Client) {
	log.Println("Connected to MQTT broker")

	topics := map[string]byte{
		"iot/+/telemetry":  1,
		"iot/+/heartbeat":  1,
		"iot/+/status":     1,
	}

	for topic, qos := range topics {
		token := client.Subscribe(topic, qos, b.createMessageHandler(topic))
		if token.Wait() && token.Error() != nil {
			log.Printf("Failed to subscribe to %s: %v", topic, token.Error())
		} else {
			log.Printf("Subscribed to %s", topic)
		}
	}
}

func (b *Broker) connectionLostHandler(client mqtt.Client, err error) {
	log.Printf("MQTT connection lost: %v", err)
}

func (b *Broker) defaultHandler(client mqtt.Client, msg mqtt.Message) {
	log.Printf("Received on unhandled topic %s: %s", msg.Topic(), string(msg.Payload()))
}

func (b *Broker) createMessageHandler(topic string) mqtt.MessageHandler {
	return func(client mqtt.Client, msg mqtt.Message) {
		b.handleMessage(msg.Topic(), msg.Payload())
	}
}

func (b *Broker) handleMessage(topic string, payload []byte) {
	parts := strings.Split(topic, "/")
	if len(parts) < 3 {
		log.Printf("Invalid topic format: %s", topic)
		return
	}

	deviceID := parts[1]
	messageType := parts[2]

	ctx := context.Background()

	switch messageType {
	case "telemetry":
		b.handleTelemetry(ctx, deviceID, payload)
	case "heartbeat":
		b.handleHeartbeat(ctx, deviceID, payload)
	case "status":
		b.handleStatus(ctx, deviceID, payload)
	default:
		log.Printf("Unknown message type: %s", messageType)
	}
}

func (b *Broker) handleTelemetry(ctx context.Context, deviceID string, payload []byte) {
	var msg TelemetryMessage
	if err := json.Unmarshal(payload, &msg); err != nil {
		log.Printf("Failed to unmarshal telemetry message: %v", err)
		return
	}

	msg.DeviceID = deviceID
	if msg.Timestamp.IsZero() {
		msg.Timestamp = time.Now()
	}

	_, err := b.telemetryService.SaveTelemetry(ctx, &telemetry.SaveTelemetryRequest{
		DeviceID:       msg.DeviceID,
		Temperature:    msg.Temperature,
		Humidity:       msg.Humidity,
		BatteryLevel:   msg.BatteryLevel,
		SignalStrength: msg.SignalStrength,
		RecordedAt:     msg.Timestamp,
	})
	if err != nil {
		log.Printf("Failed to save telemetry: %v", err)
	}

	state := &cache.DeviceState{
		DeviceID:    deviceID,
		IsOnline:    true,
		LastSeenAt:  msg.Timestamp,
		Temperature: msg.Temperature,
		Humidity:    msg.Humidity,
	}
	if err := b.cache.SetDeviceState(ctx, deviceID, state); err != nil {
		log.Printf("Failed to set device state in cache: %v", err)
	}

	if err := b.deviceService.SetDeviceOnline(ctx, deviceID); err != nil {
		log.Printf("Failed to set device online: %v", err)
	}

	log.Printf("Processed telemetry from %s: temp=%.2f, humidity=%.2f", deviceID, msg.Temperature, msg.Humidity)
}

func (b *Broker) handleHeartbeat(ctx context.Context, deviceID string, payload []byte) {
	var msg HeartbeatMessage
	if err := json.Unmarshal(payload, &msg); err != nil {
		msg.DeviceID = deviceID
		msg.Timestamp = time.Now()
	} else {
		msg.DeviceID = deviceID
	}

	if err := b.cache.SetHeartbeat(ctx, deviceID); err != nil {
		log.Printf("Failed to set heartbeat: %v", err)
	}

	if err := b.deviceService.SetDeviceOnline(ctx, deviceID); err != nil {
		log.Printf("Failed to set device online: %v", err)
	}

	state := &cache.DeviceState{
		DeviceID:   deviceID,
		IsOnline:   true,
		LastSeenAt: msg.Timestamp,
	}
	if err := b.cache.SetDeviceState(ctx, deviceID, state); err != nil {
		log.Printf("Failed to set device state in cache: %v", err)
	}

	log.Printf("Processed heartbeat from %s", deviceID)
}

func (b *Broker) handleStatus(ctx context.Context, deviceID string, payload []byte) {
	var msg StatusMessage
	if err := json.Unmarshal(payload, &msg); err != nil {
		log.Printf("Failed to unmarshal status message: %v", err)
		return
	}

	msg.DeviceID = deviceID

	state := &cache.DeviceState{
		DeviceID:   deviceID,
		IsOnline:   true,
		LastSeenAt: time.Now(),
		StatusCode: msg.StatusCode,
	}
	if err := b.cache.SetDeviceState(ctx, deviceID, state); err != nil {
		log.Printf("Failed to set device state in cache: %v", err)
	}

	log.Printf("Processed status from %s: code=%d, msg=%s", deviceID, msg.StatusCode, msg.Message)
}

func (b *Broker) Disconnect() {
	if b.client != nil && b.client.IsConnected() {
		b.client.Disconnect(3000)
	}
}

func (b *Broker) IsConnected() bool {
	return b.client != nil && b.client.IsConnected()
}
