import { Grid, Typography, Box } from '@mui/material';
import DeviceCard from './DeviceCard';
import type { Device } from '../../types';

interface TelemetryData {
  temperature?: number;
  humidity?: number;
}

interface DeviceListProps {
  devices: Device[];
  telemetryData: Record<string, TelemetryData>;
}

export default function DeviceList({ devices, telemetryData }: DeviceListProps) {
  if (devices.length === 0) {
    return (
      <Box sx={{ textAlign: 'center', py: 4 }}>
        <Typography variant="h6" color="text.secondary">
          No devices found
        </Typography>
        <Typography variant="body2" color="text.secondary">
          Add your first device to get started
        </Typography>
      </Box>
    );
  }

  return (
    <Grid container spacing={3}>
      {devices.map((device) => (
        <Grid item xs={12} sm={6} md={4} key={device.id}>
          <DeviceCard
            device={device}
            temperature={telemetryData[device.device_id]?.temperature}
            humidity={telemetryData[device.device_id]?.humidity}
          />
        </Grid>
      ))}
    </Grid>
  );
}
