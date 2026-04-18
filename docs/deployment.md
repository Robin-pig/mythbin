# Deployment Guide

## Prerequisites
- Docker 24.x+
- Docker Compose 2.24+
- 2GB RAM minimum
- 10GB disk space

## Quick Start

### 1. Clone and Configure
```bash
cd /Users/robin/project/top_mythbin

# Create environment file
cp .env.example .env
# Edit .env with your settings
```

### 2. Start Services
```bash
cd docker
docker-compose up -d

# Check status
docker-compose ps

# View logs
docker-compose logs -f
```

### 3. Verify Services
```bash
# Backend API
curl http://localhost:8080/health

# MQTT Broker
docker-compose exec mosquitto mosquitto_sub -t "test" -C 1

# PostgreSQL
docker-compose exec postgres psql -U iotuser -d iotdb -c "SELECT 1"

# Redis
docker-compose exec redis redis-cli ping
```

## Service URLs
| Service | URL |
|---------|-----|
| Frontend | http://localhost |
| Backend API | http://localhost:8080 |
| MQTT Broker | mqtt://localhost:1883 |
| PostgreSQL | localhost:5432 |
| Redis | localhost:6379 |

## ESP32 Configuration
Update `esp32/sdkconfig` with:
```
CONFIG_WIFI_SSID="your_wifi_ssid"
CONFIG_WIFI_PASSWORD="your_wifi_password"
CONFIG_MQTT_BROKER_URL="mqtt://YOUR_SERVER_IP:1883"
CONFIG_DEVICE_NAME="esp32_sensor_001"
```

## Building for Production

### Backend
```bash
cd backend
docker build -t iot-backend:latest .
```

### Frontend
```bash
cd frontend
docker build -t iot-frontend:latest .
```

### ESP32 Firmware
```bash
cd esp32
idf.py build
idf.py flash monitor
```

## Monitoring
```bash
# Container stats
docker stats

# Disk usage
docker system df

# Logs
docker-compose logs -f --tail=100
```

## Troubleshooting

### Services not starting
```bash
docker-compose down
docker-compose up -d
```

### Database migration
```bash
docker-compose exec postgres psql -U iotuser -d iotdb -f /docker-entrypoint-initdb.d/init.sql
```

### Reset everything
```bash
docker-compose down -v
docker-compose up -d
```
Warning: This deletes all data!
