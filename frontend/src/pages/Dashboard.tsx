import { useEffect } from 'react';
import { useSelector, useDispatch } from 'react-redux';
import { Grid, Typography, CircularProgress, Box, Alert, Button } from '@mui/material';
import { RootState, AppDispatch } from '../store/store';
import { fetchDevices } from '../store/deviceSlice';
import DeviceList from '../components/devices/DeviceList';
import StatsCards from '../components/statistics/StatsCards';

export default function Dashboard() {
  const dispatch = useDispatch<AppDispatch>();
  const { devices, loading, error } = useSelector((state: RootState) => state.devices);

  useEffect(() => {
    dispatch(fetchDevices());
    const interval = setInterval(() => dispatch(fetchDevices()), 30000);
    return () => clearInterval(interval);
  }, [dispatch]);

  if (loading && devices.length === 0) {
    return (
      <Box sx={{ display: 'flex', justifyContent: 'center', mt: 4 }}>
        <CircularProgress />
      </Box>
    );
  }

  if (error) {
    return (
      <Alert
        severity="error"
        action={
          <Button color="inherit" size="small" onClick={() => dispatch(fetchDevices())}>
            Retry
          </Button>
        }
      >
        {error}
      </Alert>
    );
  }

  const onlineCount = devices.filter((d) => d.is_online).length;

  return (
    <Box>
      <Typography variant="h4" gutterBottom>
        Dashboard
      </Typography>
      <StatsCards devices={devices} />
      <Typography variant="h6" sx={{ mt: 4, mb: 2 }}>
        Devices ({onlineCount} online / {devices.length} total)
      </Typography>
      <DeviceList devices={devices} telemetryData={{}} />
    </Box>
  );
}
