package handlers

import (
	"encoding/json"
	"net/http"
	"strconv"
	"time"

	"github.com/gorilla/mux"
	"github.com/mythbin/iot-backend/internal/telemetry"
)

type TelemetryHandler struct {
	service *telemetry.TelemetryService
}

func NewTelemetryHandler(service *telemetry.TelemetryService) *TelemetryHandler {
	return &TelemetryHandler{service: service}
}

func (h *TelemetryHandler) GetTelemetry(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	deviceID := vars["id"]

	query := r.URL.Query()
	limitStr := query.Get("limit")
	limit := 100
	if limitStr != "" {
		if l, err := strconv.Atoi(limitStr); err == nil && l > 0 {
			limit = l
		}
	}

	telemetries, err := h.service.GetLatestTelemetry(r.Context(), deviceID, limit)
	if err != nil {
		http.Error(w, err.Error(), http.StatusInternalServerError)
		return
	}

	if telemetries == nil {
		telemetries = []*telemetry.Telemetry{}
	}

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(telemetries)
}

func (h *TelemetryHandler) GetStats(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	deviceID := vars["id"]

	query := r.URL.Query()

	var start, end time.Time

	if startStr := query.Get("start"); startStr != "" {
		if s, err := time.Parse(time.RFC3339, startStr); err == nil {
			start = s
		}
	}

	if endStr := query.Get("end"); endStr != "" {
		if e, err := time.Parse(time.RFC3339, endStr); err == nil {
			end = e
		}
	}

	stats, err := h.service.GetTelemetryStats(r.Context(), deviceID, start, end)
	if err != nil {
		http.Error(w, err.Error(), http.StatusInternalServerError)
		return
	}

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(stats)
}
