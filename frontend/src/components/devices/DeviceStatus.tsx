import { Chip } from '@mui/material';
import { green, red } from '@mui/material/colors';

interface DeviceStatusProps {
  isOnline: boolean;
}

export default function DeviceStatus({ isOnline }: DeviceStatusProps) {
  return (
    <Chip
      label={isOnline ? 'Online' : 'Offline'}
      sx={{
        backgroundColor: isOnline ? green[100] : red[100],
        color: isOnline ? green[800] : red[800],
        fontWeight: 600,
      }}
      size="small"
    />
  );
}
