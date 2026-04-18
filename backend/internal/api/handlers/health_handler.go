package handlers

import (
	"encoding/json"
	"net/http"
	"time"

	"github.com/jackc/pgx/v5/pgxpool"
	"github.com/redis/go-redis/v9"
)

type HealthHandler struct {
	db    *pgxpool.Pool
	redis *redis.Client
}

type HealthStatus struct {
	Status    string    `json:"status"`
	Timestamp time.Time `json:"timestamp"`
	Services  struct {
		Database string `json:"database"`
		Redis    string `json:"redis"`
	} `json:"services"`
}

func NewHealthHandler(db *pgxpool.Pool, redisClient *redis.Client) *HealthHandler {
	return &HealthHandler{
		db:    db,
		redis: redisClient,
	}
}

func (h *HealthHandler) Health(w http.ResponseWriter, r *http.Request) {
	ctx := r.Context()
	status := HealthStatus{
		Status:    "healthy",
		Timestamp: time.Now(),
	}

	if err := h.db.Ping(ctx); err != nil {
		status.Services.Database = "unhealthy: " + err.Error()
		status.Status = "degraded"
	} else {
		status.Services.Database = "healthy"
	}

	if err := h.redis.Ping(ctx).Err(); err != nil {
		status.Services.Redis = "unhealthy: " + err.Error()
		status.Status = "degraded"
	} else {
		status.Services.Redis = "healthy"
	}

	statusCode := http.StatusOK
	if status.Status != "healthy" {
		statusCode = http.StatusServiceUnavailable
	}

	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(statusCode)
	json.NewEncoder(w).Encode(status)
}
