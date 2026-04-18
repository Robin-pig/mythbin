# MQTT Topic Structure

## Topic Namespace
All topics are prefixed with `iot/{device_id}/`

## Device ID Format
Device IDs are derived from the ESP32's MAC address (12 hex characters, uppercase).
Example: `AABBCC112233`

## Topics Published by Device

### Telemetry
```
Topic: iot/{device_id}/telemetry
QoS: 1
Frequency: Every 30 seconds (configurable)
Payload:
{
  "ts": 1704067200,
  "temp": 23.5,
  "humidity": 65.2,
  "battery": 87,
  "rssi": -72
}
```

### Heartbeat
```
Topic: iot/{device_id}/heartbeat
QoS: 0
Frequency: Every 60 seconds
Payload:
{
  "ts": 1704067200,
  "uptime": 86400,
  "free_heap": 40960,
  "wifi_rssi": -68
}
```

### Status Change
```
Topic: iot/{device_id}/status
QoS: 1
Triggered: On connection/disconnection
Payload:
{
  "ts": 1704067200,
  "online": true,
  "reason": "connected"
}
```

### Command Acknowledgment
```
Topic: iot/{device_id}/command/ack
QoS: 1
Triggered: When command is processed
Payload:
{
  "cmd_id": "uuid-v4",
  "status": "success",
  "result": {},
  "ts": 1704067201
}
```

## Topics Subscribed by Device

### Command
```
Topic: iot/{device_id}/command
QoS: 1
Payload:
{
  "cmd_id": "uuid-v4",
  "type": "display",
  "action": "show_message",
  "params": {
    "line1": "Hello",
    "line2": "World"
  },
  "ts": 1704067200
}
```

### Specific Command
```
Topic: iot/{device_id}/command/{command_id}
QoS: 2
```

## Command Types

### Display Commands
- `display.show_message` - Show text on OLED
- `display.clear` - Clear the display
- `display.show_icon` - Show an icon on status bar

### Device Commands
- `device.restart` - Restart the device
- `device.factory_reset` - Reset to factory defaults
- `device.update_config` - Update configuration

## QoS Levels
| Message Type | QoS | Rationale |
|-------------|-----|-----------|
| Telemetry | 1 | Important data, must arrive |
| Heartbeat | 0 | Frequent, loss acceptable |
| Status | 1 | Important state changes |
| Command | 1 | Must be received |
| Command ACK | 1 | Confirm receipt |

## Retention
- Mosquitto is configured with persistence enabled
- Messages are retained for offline devices
- Retained messages: Last will/testament on disconnect
