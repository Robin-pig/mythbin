import { configureStore } from '@reduxjs/toolkit';
import deviceReducer from './deviceSlice';
import telemetryReducer from './telemetrySlice';

export const store = configureStore({
  reducer: {
    devices: deviceReducer,
    telemetry: telemetryReducer,
  },
  middleware: (getDefaultMiddleware) =>
    getDefaultMiddleware({
      serializableCheck: {
        ignoredActions: ['persist/PERSIST'],
      },
    }),
});

export type RootState = ReturnType<typeof store.getState>;
export type AppDispatch = typeof store.dispatch;
