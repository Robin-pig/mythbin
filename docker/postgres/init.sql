-- Initialize IoT database
-- This runs automatically on first container start

-- Extensions
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- Grant privileges
GRANT ALL PRIVILEGES ON DATABASE iotdb TO iotuser;

-- Apply migrations (basic structure)
CREATE TABLE IF NOT EXISTS devices (
    id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    device_id VARCHAR(32) UNIQUE NOT NULL,
    display_name VARCHAR(64) NOT NULL,
    firmware_version VARCHAR(16),
    location VARCHAR(128),
    tags JSONB DEFAULT '[]',
    registered_at TIMESTAMP WITH TIME ZONE DEFAULT NOW(),
    last_seen_at TIMESTAMP WITH TIME ZONE,
    is_online BOOLEAN DEFAULT FALSE,
    status_code SMALLINT DEFAULT 0,
    settings JSONB DEFAULT '{}'
);

CREATE TABLE IF NOT EXISTS telemetry (
    id BIGSERIAL PRIMARY KEY,
    device_id VARCHAR(32) NOT NULL REFERENCES devices(device_id),
    recorded_at TIMESTAMP WITH TIME ZONE DEFAULT NOW(),
    temperature DECIMAL(5,2),
    humidity DECIMAL(5,2),
    battery_level SMALLINT,
    signal_strength SMALLINT
);

CREATE INDEX IF NOT EXISTS idx_telemetry_device_time ON telemetry(device_id, recorded_at DESC);
CREATE INDEX IF NOT EXISTS idx_telemetry_time ON telemetry(recorded_at DESC);

CREATE TABLE IF NOT EXISTS commands (
    id BIGSERIAL PRIMARY KEY,
    device_id VARCHAR(32) NOT NULL REFERENCES devices(device_id),
    command_id VARCHAR(64) NOT NULL,
    command_type VARCHAR(32) NOT NULL,
    payload JSONB,
    status VARCHAR(16) DEFAULT 'pending',
    created_at TIMESTAMP WITH TIME ZONE DEFAULT NOW(),
    sent_at TIMESTAMP WITH TIME ZONE,
    acked_at TIMESTAMP WITH TIME ZONE,
    response JSONB
);

CREATE INDEX IF NOT EXISTS idx_commands_device ON commands(device_id, created_at DESC);
