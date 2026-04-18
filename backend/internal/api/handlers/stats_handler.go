package handlers

import (
	"encoding/json"
	"net/http"

	"github.com/jackc/pgx/v5/pgxpool"
)

type StatsHandler struct {
	db *pgxpool.Pool
}

type OverviewStats struct {
	TotalDevices    int64 `json:"total_devices"`
	OnlineDevices   int64 `json:"online_devices"`
	OfflineDevices  int64 `json:"offline_devices"`
	TotalTelemetry  int64 `json:"total_telemetry"`
	TotalCommands   int64 `json:"total_commands"`
	PendingCommands int64 `json:"pending_commands"`
}

func NewStatsHandler(db *pgxpool.Pool) *StatsHandler {
	return &StatsHandler{db: db}
}

func (h *StatsHandler) GetOverview(w http.ResponseWriter, r *http.Request) {
	ctx := r.Context()

	var stats OverviewStats

	err := h.db.QueryRow(ctx, `
		SELECT
			COUNT(*) as total_devices,
			COUNT(*) FILTER (WHERE is_online = true) as online_devices,
			COUNT(*) FILTER (WHERE is_online = false) as offline_devices
		FROM devices
	`).Scan(&stats.TotalDevices, &stats.OnlineDevices, &stats.OfflineDevices)
	if err != nil {
		http.Error(w, "Failed to get device stats: "+err.Error(), http.StatusInternalServerError)
		return
	}

	err = h.db.QueryRow(ctx, `SELECT COUNT(*) FROM telemetry`).Scan(&stats.TotalTelemetry)
	if err != nil {
		http.Error(w, "Failed to get telemetry count: "+err.Error(), http.StatusInternalServerError)
		return
	}

	err = h.db.QueryRow(ctx, `
		SELECT COUNT(*), COUNT(*) FILTER (WHERE status = 'pending') FROM commands
	`).Scan(&stats.TotalCommands, &stats.PendingCommands)
	if err != nil {
		http.Error(w, "Failed to get command stats: "+err.Error(), http.StatusInternalServerError)
		return
	}

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(stats)
}
