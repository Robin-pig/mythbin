package api

import (
	"net/http"
	"time"

	"github.com/gorilla/mux"
	"github.com/jackc/pgx/v5/pgxpool"
	"github.com/mythbin/iot-backend/internal/api/handlers"
	"github.com/mythbin/iot-backend/internal/api/middleware"
	"github.com/redis/go-redis/v9"
)

type Router struct {
	*mux.Router
	deviceHandler    *handlers.DeviceHandler
	telemetryHandler *handlers.TelemetryHandler
	statsHandler     *handlers.StatsHandler
	healthHandler    *handlers.HealthHandler
}

func NewRouter(
	db *pgxpool.Pool,
	redisClient *redis.Client,
	deviceHandler *handlers.DeviceHandler,
	telemetryHandler *handlers.TelemetryHandler,
) *Router {
	router := mux.NewRouter()

	statsHandler := handlers.NewStatsHandler(db)
	healthHandler := handlers.NewHealthHandler(db, redisClient)

	r := &Router{
		Router:           router,
		deviceHandler:    deviceHandler,
		telemetryHandler: telemetryHandler,
		statsHandler:     statsHandler,
		healthHandler:    healthHandler,
	}

	return r
}

func (r *Router) SetupRoutes() {
	r.Use(middleware.LoggingMiddleware)

	middleware.ApplyCORS(r.Router)
	middleware.ApplyRateLimit(r.Router, 100, time.Minute)

	r.HandleFunc("/health", r.healthHandler.Health).Methods(http.MethodGet)

	api := r.PathPrefix("/api").Subrouter()

	api.HandleFunc("/devices", r.deviceHandler.GetAllDevices).Methods(http.MethodGet)
	api.HandleFunc("/devices", r.deviceHandler.CreateDevice).Methods(http.MethodPost)
	api.HandleFunc("/devices/{id}", r.deviceHandler.GetDevice).Methods(http.MethodGet)
	api.HandleFunc("/devices/{id}", r.deviceHandler.UpdateDevice).Methods(http.MethodPut)
	api.HandleFunc("/devices/{id}", r.deviceHandler.DeleteDevice).Methods(http.MethodDelete)

	api.HandleFunc("/devices/{id}/telemetry", r.telemetryHandler.GetTelemetry).Methods(http.MethodGet)
	api.HandleFunc("/devices/{id}/stats", r.telemetryHandler.GetStats).Methods(http.MethodGet)

	api.HandleFunc("/stats/overview", r.statsHandler.GetOverview).Methods(http.MethodGet)
}

func (r *Router) ServeHTTP(w http.ResponseWriter, req *http.Request) {
	r.Router.ServeHTTP(w, req)
}
