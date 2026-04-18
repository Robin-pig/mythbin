import { useDispatch, useSelector } from 'react-redux';
import type { TypedUseSelectorHook } from 'react-redux';
import { useEffect, useCallback } from 'react';
import type { AppDispatch, RootState } from '../store/store';
import {
  fetchLatestTelemetry,
  fetchTelemetryStats,
  fetchTelemetryHistory,
  clearTelemetryError,
  clearStats,
} from '../store/telemetrySlice';
import type { TelemetryStats } from '../types';

export const useTelemetry = (deviceId?: string) => {
  const dispatch = useDispatch<AppDispatch>();
  const { latestReadings, stats, history, loading, error } = useSelector(
    (state: RootState) => state.telemetry
  );

  const fetchLatest = useCallback(() => {
    if (deviceId) {
      dispatch(fetchLatestTelemetry(deviceId));
    }
  }, [deviceId, dispatch]);

  const fetchStats = useCallback(
    (period: string) => {
      if (deviceId) {
        dispatch(fetchTelemetryStats({ deviceId, period }));
      }
    },
    [deviceId, dispatch]
  );

  const fetchHistory = useCallback(
    (limit?: number) => {
      if (deviceId) {
        dispatch(fetchTelemetryHistory({ deviceId, limit }));
      }
    },
    [deviceId, dispatch]
  );

  const clearError = useCallback(() => {
    dispatch(clearTelemetryError());
  }, [dispatch]);

  const getLatestReading = useCallback((): TelemetryStats | null => {
    if (!deviceId) return null;
    return latestReadings[deviceId] as unknown as TelemetryStats;
  }, [deviceId, latestReadings]);

  const getStatsForPeriod = useCallback(
    (period: string): TelemetryStats | null => {
      if (!deviceId) return null;
      const key = `${deviceId}-${period}`;
      return stats[key] || null;
    },
    [deviceId, stats]
  );

  const getDeviceHistory = useCallback(() => {
    if (!deviceId) return [];
    return history[deviceId] || [];
  }, [deviceId, history]);

  return {
    latestReading: deviceId ? latestReadings[deviceId] : null,
    stats: deviceId ? stats[`${deviceId}-`] : null,
    history: getDeviceHistory(),
    loading,
    error,
    fetchLatest,
    fetchStats,
    fetchHistory,
    clearError,
    getLatestReading,
    getStatsForPeriod,
  };
};

export const useAppDispatch: () => AppDispatch = useDispatch;
export const useAppSelector: TypedUseSelectorHook<RootState> = useSelector;
