# IoT Platform API Documentation

## Base URL
```
http://localhost:8080/api
```

## Endpoints

### Health Check
```
GET /health
Response: { "status": "ok", "timestamp": "2024-01-01T00:00:00Z" }
```

### Devices

#### List All Devices
```
GET /api/devices
Response: {
  "devices": [
    {
      "id": "uuid",
      "device_id": "AABBCC112233",
      "display_name": "Living Room Sensor",
      "firmware_version": "1.0.0",
      "location": "Living Room",
      "is_online": true,
      "last_seen_at": "2024-01-01T00:00:00Z",
      "registered_at": "2024-01-01T00:00:00Z"
    }
  ]
}
```

#### Get Device
```
GET /api/devices/{id}
Response: Device object
```

#### Create Device
```
POST /api/devices
Body: {
  "device_id": "AABBCC112233",
  "display_name": "Living Room Sensor",
  "location": "Living Room"
}
Response: Created device object
```

#### Update Device
```
PUT /api/devices/{id}
Body: {
  "display_name": "New Name",
  "location": "Bedroom"
}
Response: Updated device object
```

#### Delete Device
```
DELETE /api/devices/{id}
Response: { "success": true }
```

### Telemetry

#### Get Device Telemetry
```
GET /api/devices/{id}/telemetry?limit=100
Response: {
  "telemetry": [
    {
      "id": 1,
      "device_id": "AABBCC112233",
      "recorded_at": "2024-01-01T00:00:00Z",
      "temperature": 23.5,
      "humidity": 65.2,
      "battery_level": 87,
      "signal_strength": -72
    }
  ]
}
```

#### Get Device Statistics
```
GET /api/devices/{id}/stats?period=24h
Query params: period=1h, 6h, 24h, 7d, 30d
Response: {
  "device_id": "AABBCC112233",
  "period": "24h",
  "temperature": {
    "min": 20.1,
    "max": 25.8,
    "avg": 23.2
  },
  "humidity": {
    "min": 60.0,
    "max": 70.5,
    "avg": 65.3
  },
  "count": 2880
}
```

### Statistics Overview
```
GET /api/stats/overview
Response: {
  "total_devices": 10,
  "online_devices": 8,
  "total_telemetry_records": 100000,
  "last_24h_records": 28800
}
```

## Error Responses
```json
{
  "error": "error_code",
  "message": "Human readable message"
}
```

Error codes: `not_found`, `validation_error`, `internal_error`
