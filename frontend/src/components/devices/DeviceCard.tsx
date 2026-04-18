import { Card, CardContent, Typography, Box, Grid } from '@mui/material';
import { Thermostat, WaterDrop } from '@mui/icons-material';
import type { Device } from '../../types';
import DeviceStatus from './DeviceStatus';

interface DeviceCardProps {
  device: Device;
  temperature?: number;
  humidity?: number;
}

export default function DeviceCard({ device, temperature, humidity }: DeviceCardProps) {
  return (
    <Card sx={{ height: '100%', display: 'flex', flexDirection: 'column' }}>
      <CardContent>
        <Box sx={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', mb: 2 }}>
          <Typography variant="h6" component="div">
            {device.display_name}
          </Typography>
          <DeviceStatus isOnline={device.is_online} />
        </Box>
        <Typography variant="body2" color="text.secondary" gutterBottom>
          ID: {device.device_id}
        </Typography>
        {device.location && (
          <Typography variant="body2" color="text.secondary">
            Location: {device.location}
          </Typography>
        )}
        {device.firmware_version && (
          <Typography variant="body2" color="text.secondary">
            Firmware: {device.firmware_version}
          </Typography>
        )}
        <Grid container spacing={2} sx={{ mt: 2 }}>
          <Grid item xs={6}>
            <Box sx={{ display: 'flex', alignItems: 'center', gap: 1 }}>
              <Thermostat color="primary" />
              <Typography variant="h6">
                {temperature !== undefined ? `${temperature.toFixed(1)}°C` : '--'}
              </Typography>
            </Box>
          </Grid>
          <Grid item xs={6}>
            <Box sx={{ display: 'flex', alignItems: 'center', gap: 1 }}>
              <WaterDrop color="primary" />
              <Typography variant="h6">
                {humidity !== undefined ? `${humidity.toFixed(1)}%` : '--'}
              </Typography>
            </Box>
          </Grid>
        </Grid>
      </CardContent>
    </Card>
  );
}
