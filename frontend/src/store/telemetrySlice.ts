import { createSlice, createAsyncThunk, PayloadAction } from '@reduxjs/toolkit';
import { telemetryApi } from '../api/telemetryApi';
import type { Telemetry, TelemetryStats } from '../types';

interface TelemetryState {
  latestReadings: Record<string, Telemetry>;
  stats: Record<string, TelemetryStats>;
  history: Record<string, Telemetry[]>;
  loading: boolean;
  error: string | null;
}

const initialState: TelemetryState = {
  latestReadings: {},
  stats: {},
  history: {},
  loading: false,
  error: null,
};

export const fetchLatestTelemetry = createAsyncThunk(
  'telemetry/fetchLatest',
  async (deviceId: string) => {
    const response = await telemetryApi.getLatest(deviceId);
    return { deviceId, data: response.data };
  }
);

export const fetchTelemetryStats = createAsyncThunk(
  'telemetry/fetchStats',
  async ({ deviceId, period }: { deviceId: string; period: string }) => {
    const response = await telemetryApi.getStats(deviceId, period);
    return { deviceId, period, data: response.data };
  }
);

export const fetchTelemetryHistory = createAsyncThunk(
  'telemetry/fetchHistory',
  async ({ deviceId, limit }: { deviceId: string; limit?: number }) => {
    const response = await telemetryApi.getHistory(deviceId, limit || 100);
    return { deviceId, data: response.data };
  }
);

const telemetrySlice = createSlice({
  name: 'telemetry',
  initialState,
  reducers: {
    clearTelemetryError: (state) => {
      state.error = null;
    },
    clearStats: (state, action: PayloadAction<string>) => {
      delete state.stats[action.payload];
    },
  },
  extraReducers: (builder) => {
    builder
      .addCase(fetchLatestTelemetry.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(
        fetchLatestTelemetry.fulfilled,
        (state, action: PayloadAction<{ deviceId: string; data: Telemetry }>) => {
          state.loading = false;
          state.latestReadings[action.payload.deviceId] = action.payload.data;
        }
      )
      .addCase(fetchLatestTelemetry.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to fetch telemetry';
      })
      .addCase(fetchTelemetryStats.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(
        fetchTelemetryStats.fulfilled,
        (
          state,
          action: PayloadAction<{ deviceId: string; period: string; data: TelemetryStats }>
        ) => {
          state.loading = false;
          const key = `${action.payload.deviceId}-${action.payload.period}`;
          state.stats[key] = action.payload.data;
        }
      )
      .addCase(fetchTelemetryStats.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to fetch stats';
      })
      .addCase(fetchTelemetryHistory.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(
        fetchTelemetryHistory.fulfilled,
        (state, action: PayloadAction<{ deviceId: string; data: Telemetry[] }>) => {
          state.loading = false;
          state.history[action.payload.deviceId] = action.payload.data;
        }
      )
      .addCase(fetchTelemetryHistory.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to fetch history';
      });
  },
});

export const { clearTelemetryError, clearStats } = telemetrySlice.actions;
export default telemetrySlice.reducer;
