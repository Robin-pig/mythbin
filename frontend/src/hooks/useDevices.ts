import { useSelector, useDispatch } from 'react-redux';
import type { TypedUseSelectorHook } from 'react-redux';
import type { RootState, AppDispatch } from '../store/store';
import {
  fetchDevices,
  fetchDevice,
  createDevice,
  updateDevice,
  deleteDevice,
  setSelectedDevice,
  clearError,
} from '../store/deviceSlice';
import type { Device } from '../types';

export const useDevices = () => {
  const dispatch = useDispatch<AppDispatch>();
  const { devices, selectedDevice, loading, error } = useSelector(
    (state: RootState) => state.devices
  );

  return {
    devices,
    selectedDevice,
    loading,
    error,
    fetchDevices: () => dispatch(fetchDevices()),
    fetchDevice: (id: string) => dispatch(fetchDevice(id)),
    createDevice: (data: Partial<Device>) => dispatch(createDevice(data)),
    updateDevice: (id: string, data: Partial<Device>) =>
      dispatch(updateDevice({ id, data })),
    deleteDevice: (id: string) => dispatch(deleteDevice(id)),
    setSelectedDevice: (device: Device | null) => dispatch(setSelectedDevice(device)),
    clearError: () => dispatch(clearError()),
  };
};

export const useAppDispatch: () => AppDispatch = useDispatch;
export const useAppSelector: TypedUseSelectorHook<RootState> = useSelector;
