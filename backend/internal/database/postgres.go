package database

import (
	"context"
	"fmt"
	"time"

	"github.com/jackc/pgx/v5/pgxpool"
)

type PostgresDB struct {
	Pool *pgxpool.Pool
}

func NewPostgresDB(ctx context.Context, databaseURL string) (*PostgresDB, error) {
	poolConfig, err := pgxpool.ParseConfig(databaseURL)
	if err != nil {
		return nil, fmt.Errorf("failed to parse database URL: %w", err)
	}

	poolConfig.MaxConns = 25
	poolConfig.MinConns = 5
	poolConfig.MaxConnLifetime = time.Hour
	poolConfig.MaxConnIdleTime = 30 * time.Minute
	poolConfig.HealthCheckPeriod = time.Minute

	pool, err := pgxpool.NewWithConfig(ctx, poolConfig)
	if err != nil {
		return nil, fmt.Errorf("failed to create connection pool: %w", err)
	}

	if err := pool.Ping(ctx); err != nil {
		pool.Close()
		return nil, fmt.Errorf("failed to ping database: %w", err)
	}

	return &PostgresDB{Pool: pool}, nil
}

func (db *PostgresDB) Close() {
	if db.Pool != nil {
		db.Pool.Close()
	}
}

func (db *PostgresDB) RunMigrations(ctx context.Context) error {
	migrationSQL := `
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
	`

	_, err := db.Pool.Exec(ctx, migrationSQL)
	if err != nil {
		return fmt.Errorf("failed to run migrations: %w", err)
	}

	return nil
}
