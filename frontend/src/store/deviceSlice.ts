import { createSlice, createAsyncThunk, PayloadAction } from '@reduxjs/toolkit';
import { deviceApi } from '../api/deviceApi';
import type { Device } from '../types';

interface DeviceState {
  devices: Device[];
  selectedDevice: Device | null;
  loading: boolean;
  error: string | null;
}

const initialState: DeviceState = {
  devices: [],
  selectedDevice: null,
  loading: false,
  error: null,
};

export const fetchDevices = createAsyncThunk('devices/fetchAll', async () => {
  const response = await deviceApi.getAll();
  return response.data;
});

export const fetchDevice = createAsyncThunk(
  'devices/fetchOne',
  async (id: string) => {
    const response = await deviceApi.getOne(id);
    return response.data;
  }
);

export const createDevice = createAsyncThunk(
  'devices/create',
  async (data: Partial<Device>) => {
    const response = await deviceApi.create(data);
    return response.data;
  }
);

export const updateDevice = createAsyncThunk(
  'devices/update',
  async ({ id, data }: { id: string; data: Partial<Device> }) => {
    const response = await deviceApi.update(id, data);
    return response.data;
  }
);

export const deleteDevice = createAsyncThunk(
  'devices/delete',
  async (id: string) => {
    await deviceApi.delete(id);
    return id;
  }
);

const deviceSlice = createSlice({
  name: 'devices',
  initialState,
  reducers: {
    setSelectedDevice: (state, action: PayloadAction<Device | null>) => {
      state.selectedDevice = action.payload;
    },
    clearError: (state) => {
      state.error = null;
    },
  },
  extraReducers: (builder) => {
    builder
      .addCase(fetchDevices.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(fetchDevices.fulfilled, (state, action: PayloadAction<Device[]>) => {
        state.loading = false;
        state.devices = action.payload;
      })
      .addCase(fetchDevices.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to fetch devices';
      })
      .addCase(fetchDevice.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(fetchDevice.fulfilled, (state, action: PayloadAction<Device>) => {
        state.loading = false;
        state.selectedDevice = action.payload;
      })
      .addCase(fetchDevice.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to fetch device';
      })
      .addCase(createDevice.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(createDevice.fulfilled, (state, action: PayloadAction<Device>) => {
        state.loading = false;
        state.devices.push(action.payload);
      })
      .addCase(createDevice.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to create device';
      })
      .addCase(updateDevice.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(updateDevice.fulfilled, (state, action: PayloadAction<Device>) => {
        state.loading = false;
        const index = state.devices.findIndex((d) => d.id === action.payload.id);
        if (index !== -1) {
          state.devices[index] = action.payload;
        }
        if (state.selectedDevice?.id === action.payload.id) {
          state.selectedDevice = action.payload;
        }
      })
      .addCase(updateDevice.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to update device';
      })
      .addCase(deleteDevice.pending, (state) => {
        state.loading = true;
        state.error = null;
      })
      .addCase(deleteDevice.fulfilled, (state, action: PayloadAction<string>) => {
        state.loading = false;
        state.devices = state.devices.filter((d) => d.id !== action.payload);
        if (state.selectedDevice?.id === action.payload) {
          state.selectedDevice = null;
        }
      })
      .addCase(deleteDevice.rejected, (state, action) => {
        state.loading = false;
        state.error = action.error.message || 'Failed to delete device';
      });
  },
});

export const { setSelectedDevice, clearError } = deviceSlice.actions;
export default deviceSlice.reducer;
