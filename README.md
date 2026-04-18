# IoT Sensor Platform

A full-stack IoT platform for monitoring temperature and humidity using ESP32 devices.

## Features

- **ESP32 Device**: DHT11 sensor, OLED display, MQTT5.0 connectivity
- **Backend**: Go service with PostgreSQL and Redis
- **Frontend**: React + Material UI dashboard
- **Real-time**: MQTT-based telemetry streaming

## Tech Stack

| Layer | Technology |
|-------|------------|
| Device | ESP32, ESP-IDF 5.3, MQTT 5.0 |
| Sensor | DHT11 temperature/humidity |
| Display | 0.96" IIC OLED (SSD1306) |
| Backend | Go 1.22, PostgreSQL 16, Redis 7 |
| Broker | Eclipse Mosquitto 2.0 |
| Frontend | React 18, MUI 5, Redux Toolkit |
| Infrastructure | Docker, Docker Compose |

## Project Structure

```
.
├── esp32/          # ESP32 firmware
├── backend/         # Go backend API
├── frontend/        # React frontend
├── docker/          # Docker Compose
└── docs/            # Documentation
```

## Getting Started

See [docs/deployment.md](docs/deployment.md) for detailed setup instructions.

### Quick Start
```bash
cd docker
docker-compose up -d
```

### ESP32 Development
```bash
cd esp32
idf.py build && idf.py flash monitor
```

## Documentation

- [API Documentation](docs/api.md)
- [MQTT Topics](docs/mqtt.md)
- [Deployment Guide](docs/deployment.md)

## License

MIT
