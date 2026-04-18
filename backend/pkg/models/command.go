package models

import "time"

type Command struct {
	ID          int64                  `json:"id"`
	DeviceID    string                 `json:"device_id"`
	CommandID   string                 `json:"command_id"`
	CommandType string                 `json:"command_type"`
	Payload     map[string]interface{} `json:"payload,omitempty"`
	Status      string                 `json:"status"`
	CreatedAt   time.Time              `json:"created_at"`
	SentAt      *time.Time             `json:"sent_at,omitempty"`
	AckedAt     *time.Time             `json:"acked_at,omitempty"`
	Response    map[string]interface{} `json:"response,omitempty"`
}

type SendCommandRequest struct {
	DeviceID    string                 `json:"device_id" binding:"required"`
	CommandType string                 `json:"command_type" binding:"required"`
	Payload     map[string]interface{} `json:"payload"`
}

const (
	CommandStatusPending  = "pending"
	CommandStatusSent     = "sent"
	CommandStatusAcked    = "acked"
	CommandStatusFailed   = "failed"
)
