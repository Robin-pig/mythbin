package main

import (
	"context"
	"fmt"
	"log"
	"net/http"
	"os"
	"os/signal"
	"syscall"
	"time"

	"github.com/mythbin/iot-backend/internal/api"
	"github.com/mythbin/iot-backend/internal/api/handlers"
	"github.com/mythbin/iot-backend/internal/cache"
	"github.com/mythbin/iot-backend/internal/config"
	"github.com/mythbin/iot-backend/internal/database"
	"github.com/mythbin/iot-backend/internal/device"
	"github.com/mythbin/iot-backend/internal/mqtt"
	"github.com/mythbin/iot-backend/internal/telemetry"
)

func main() {
	ctx := context.Background()

	cfg, err := config.Load()
	if err != nil {
		log.Fatalf("Failed to load config: %v", err)
	}

	log.Println("Connecting to PostgreSQL...")
	db, err := database.NewPostgresDB(ctx, cfg.DatabaseURL)
	if err != nil {
		log.Fatalf("Failed to connect to PostgreSQL: %v", err)
	}
	defer db.Close()
	log.Println("Connected to PostgreSQL")

	if err := db.RunMigrations(ctx); err != nil {
		log.Fatalf("Failed to run migrations: %v", err)
	}
	log.Println("Database migrations completed")

	log.Println("Connecting to Redis...")
	redisCache, err := cache.NewRedisCache(ctx, cfg.RedisURL)
	if err != nil {
		log.Fatalf("Failed to connect to Redis: %v", err)
	}
	defer redisCache.Close()
	log.Println("Connected to Redis")

	deviceRepo := device.NewDeviceRepository(db.Pool)
	deviceSvc := device.NewDeviceService(deviceRepo, redisCache)

	telemetryRepo := telemetry.NewTelemetryRepository(db.Pool)
	telemetrySvc := telemetry.NewTelemetryService(telemetryRepo)

	deviceHandler := handlers.NewDeviceHandler(deviceSvc)
	telemetryHandler := handlers.NewTelemetryHandler(telemetrySvc)

	router := api.NewRouter(db.Pool, redisCache.Client(), deviceHandler, telemetryHandler)
	router.SetupRoutes()

	log.Println("Starting MQTT broker subscriber...")
	broker := mqtt.NewBroker(deviceSvc, telemetrySvc, redisCache)
	if err := broker.Connect(ctx, cfg.MQTTBrokerURL); err != nil {
		log.Printf("Warning: Failed to connect to MQTT broker: %v", err)
		log.Println("Continuing without MQTT support...")
	} else {
		log.Println("Connected to MQTT broker")
		defer broker.Disconnect()
	}

	server := &http.Server{
		Addr:         fmt.Sprintf(":%s", cfg.HTTPPort),
		Handler:      router,
		ReadTimeout:  30 * time.Second,
		WriteTimeout: 30 * time.Second,
		IdleTimeout:  60 * time.Second,
	}

	go func() {
		log.Printf("Starting HTTP server on port %s...", cfg.HTTPPort)
		if err := server.ListenAndServe(); err != nil && err != http.ErrServerClosed {
			log.Fatalf("Failed to start HTTP server: %v", err)
		}
	}()

	log.Println("Server is running. Press Ctrl+C to shut down.")

	quit := make(chan os.Signal, 1)
	signal.Notify(quit, syscall.SIGINT, syscall.SIGTERM)
	<-quit

	log.Println("Shutting down server...")

	shutdownCtx, cancel := context.WithTimeout(context.Background(), 30*time.Second)
	defer cancel()

	if err := server.Shutdown(shutdownCtx); err != nil {
		log.Printf("Server forced to shutdown: %v", err)
	}

	log.Println("Server exited properly")
}
