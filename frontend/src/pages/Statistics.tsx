import { useEffect, useState } from 'react';
import {
  Box,
  Typography,
  FormControl,
  InputLabel,
  Select,
  MenuItem,
  CircularProgress,
  Alert,
  Grid,
  Paper,
  Divider,
} from '@mui/material';
import { useDevices } from '../hooks/useDevices';
import { useTelemetry } from '../hooks/useTelemetry';
import TemperatureChart from '../components/statistics/TemperatureChart';
import HumidityChart from '../components/statistics/HumidityChart';

const PERIOD_OPTIONS = [
  { value: '1h', label: 'Last Hour' },
  { value: '6h', label: 'Last 6 Hours' },
  { value: '24h', label: 'Last 24 Hours' },
  { value: '7d', label: 'Last 7 Days' },
  { value: '30d', label: 'Last 30 Days' },
];

export default function Statistics() {
  const { devices, loading: devicesLoading, fetchDevices } = useDevices();
  const [selectedDeviceId, setSelectedDeviceId] = useState<string>('');
  const [selectedPeriod, setSelectedPeriod] = useState<string>('24h');

  const {
    history,
    loading: telemetryLoading,
    error,
    fetchHistory,
    fetchStats,
  } = useTelemetry(selectedDeviceId);

  useEffect(() => {
    fetchDevices();
  }, [fetchDevices]);

  useEffect(() => {
    if (devices.length > 0 && !selectedDeviceId) {
      setSelectedDeviceId(devices[0].id);
    }
  }, [devices, selectedDeviceId]);

  useEffect(() => {
    if (selectedDeviceId) {
      fetchHistory(200);
      fetchStats(selectedPeriod);
    }
  }, [selectedDeviceId, selectedPeriod, fetchHistory, fetchStats]);

  if (devicesLoading && devices.length === 0) {
    return (
      <Box sx={{ display: 'flex', justifyContent: 'center', mt: 4 }}>
        <CircularProgress />
      </Box>
    );
  }

  const selectedDevice = devices.find((d) => d.id === selectedDeviceId);

  return (
    <Box>
      <Typography variant="h4" gutterBottom>
        Statistics
      </Typography>

      <Grid container spacing={2} sx={{ mb: 4 }}>
        <Grid item xs={12} sm={6} md={4}>
          <FormControl fullWidth>
            <InputLabel>Device</InputLabel>
            <Select
              value={selectedDeviceId}
              label="Device"
              onChange={(e) => setSelectedDeviceId(e.target.value)}
            >
              {devices.map((device) => (
                <MenuItem key={device.id} value={device.id}>
                  {device.display_name} ({device.device_id})
                </MenuItem>
              ))}
            </Select>
          </FormControl>
        </Grid>
        <Grid item xs={12} sm={6} md={4}>
          <FormControl fullWidth>
            <InputLabel>Time Period</InputLabel>
            <Select
              value={selectedPeriod}
              label="Time Period"
              onChange={(e) => setSelectedPeriod(e.target.value)}
            >
              {PERIOD_OPTIONS.map((option) => (
                <MenuItem key={option.value} value={option.value}>
                  {option.label}
                </MenuItem>
              ))}
            </Select>
          </FormControl>
        </Grid>
      </Grid>

      {error && (
        <Alert severity="error" sx={{ mb: 2 }}>
          {error}
        </Alert>
      )}

      {!selectedDeviceId ? (
        <Alert severity="info">Please select a device to view statistics</Alert>
      ) : (
        <Box>
          <Typography variant="h6" sx={{ mb: 2 }}>
            {selectedDevice?.display_name} -{' '}
            {PERIOD_OPTIONS.find((p) => p.value === selectedPeriod)?.label}
          </Typography>

          {telemetryLoading && history.length === 0 ? (
            <Box sx={{ display: 'flex', justifyContent: 'center', py: 4 }}>
              <CircularProgress />
            </Box>
          ) : history.length === 0 ? (
            <Alert severity="info">No telemetry data available for this device</Alert>
          ) : (
            <Grid container spacing={3}>
              <Grid item xs={12}>
                <TemperatureChart data={history} />
              </Grid>
              <Grid item xs={12}>
                <HumidityChart data={history} />
              </Grid>
            </Grid>
          )}

          {history.length > 0 && (
            <Paper sx={{ mt: 3, p: 3 }}>
              <Typography variant="h6" gutterBottom>
                Data Summary
              </Typography>
              <Divider sx={{ my: 2 }} />
              <Grid container spacing={3}>
                <Grid item xs={12} md={6}>
                  <Typography variant="subtitle2" color="text.secondary">
                    Temperature
                  </Typography>
                  <Typography variant="body1">
                    Min:{' '}
                    {Math.min(...history.map((h) => h.temperature)).toFixed(1)}°C | Max:{' '}
                    {Math.max(...history.map((h) => h.temperature)).toFixed(1)}°C | Avg:{' '}
                    {(
                      history.reduce((sum, h) => sum + h.temperature, 0) / history.length
                    ).toFixed(1)}
                    °C
                  </Typography>
                </Grid>
                <Grid item xs={12} md={6}>
                  <Typography variant="subtitle2" color="text.secondary">
                    Humidity
                  </Typography>
                  <Typography variant="body1">
                    Min:{' '}
                    {Math.min(...history.map((h) => h.humidity)).toFixed(1)}% | Max:{' '}
                    {Math.max(...history.map((h) => h.humidity)).toFixed(1)}% | Avg:{' '}
                    {(
                      history.reduce((sum, h) => sum + h.humidity, 0) / history.length
                    ).toFixed(1)}
                    %
                  </Typography>
                </Grid>
              </Grid>
              <Typography variant="caption" color="text.secondary" sx={{ mt: 2, display: 'block' }}>
                Based on {history.length} data points
              </Typography>
            </Paper>
          )}
        </Box>
      )}
    </Box>
  );
}
