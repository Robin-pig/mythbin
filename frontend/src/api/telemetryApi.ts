import api from './client';
import type { Telemetry, TelemetryStats } from '../types';

export const telemetryApi = {
  getLatest: (deviceId: string) => api.get<Telemetry>(`/devices/${deviceId}/telemetry`),
  getStats: (deviceId: string, period: string) =>
    api.get<TelemetryStats>(`/devices/${deviceId}/stats?period=${period}`),
  getHistory: (deviceId: string, limit: number = 100) =>
    api.get<Telemetry[]>(`/devices/${deviceId}/telemetry/history?limit=${limit}`),
};
