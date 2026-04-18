export interface Device {
  id: string;
  device_id: string;
  display_name: string;
  firmware_version?: string;
  location?: string;
  is_online: boolean;
  last_seen_at: string;
  registered_at: string;
}

export interface Telemetry {
  id: number;
  device_id: string;
  recorded_at: string;
  temperature: number;
  humidity: number;
  battery_level?: number;
  signal_strength?: number;
}

export interface TelemetryStats {
  device_id: string;
  period: string;
  temperature: { min: number; max: number; avg: number };
  humidity: { min: number; max: number; avg: number };
  count: number;
}
