---
name: IoT Sensor Platform
description: Full-stack IoT platform with ESP32 sensors, Go backend, and React frontend
version: 1.0.0
---

# IoT Sensor Platform

## Project Structure

```
/Users/robin/project/top_mythbin/
├── esp32/           # ESP32 firmware (ESP-IDF, MQTT5.0)
├── backend/          # Go backend service
├── frontend/         # React + MUI frontend
├── docker/          # Docker Compose setup
├── docs/            # Documentation
└── CLAUDE.md        # This file
```

## Quick Commands

### Development

**Backend:**
```bash
cd backend
go run ./cmd/server
# Runs on http://localhost:8080
```

**Frontend:**
```bash
cd frontend
npm install
npm run dev
# Runs on http://localhost:3000
```

**ESP32:**
```bash
cd esp32
idf.py build
idf.py flash monitor
```

### Docker Deployment
```bash
cd docker
docker-compose up -d
```

### Build ESP32
```bash
cd esp32
export IDF_PATH=/Users/robin/esp/.espressif/v5.5.3/esp-idf
source $IDF_PATH/export.sh
idf.py build
```

## Key Files

| Component | Entry Point | Description |
|-----------|-------------|-------------|
| ESP32 | `esp32/main/main.c` | Device firmware |
| Backend | `backend/cmd/server/main.go` | API server |
| Frontend | `frontend/src/App.tsx` | React app |
| Docker | `docker/docker-compose.yml` | Container orchestration |

## Environment Variables

### Backend
- `DATABASE_URL` - PostgreSQL connection string
- `REDIS_URL` - Redis connection string
- `MQTT_BROKER_URL` - MQTT broker URL
- `HTTP_PORT` - HTTP server port

### ESP32 (sdkconfig)
- `CONFIG_WIFI_SSID` - WiFi SSID
- `CONFIG_WIFI_PASSWORD` - WiFi password
- `CONFIG_MQTT_BROKER_URL` - MQTT broker URL

## Architecture

- **ESP32**: MQTT5.0 client, DHT11 sensor, SSD1306 OLED display
- **Backend**: Go + PostgreSQL + Redis + Mosquitto MQTT
- **Frontend**: React + MUI + Redux Toolkit + Recharts
- **MQTT Topics**: `iot/{device_id}/telemetry|heartbeat|status|command`

## ESP-IDF Path
```
/Users/robin/esp/.espressif/v5.5.3/esp-idf
```
