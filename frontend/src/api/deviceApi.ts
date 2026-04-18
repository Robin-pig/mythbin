import api from './client';
import type { Device } from '../types';

export const deviceApi = {
  getAll: () => api.get<Device[]>('/devices'),
  getOne: (id: string) => api.get<Device>(`/devices/${id}`),
  create: (data: Partial<Device>) => api.post<Device>('/devices', data),
  update: (id: string, data: Partial<Device>) => api.put<Device>(`/devices/${id}`, data),
  delete: (id: string) => api.delete(`/devices/${id}`),
};
