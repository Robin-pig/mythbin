import { Paper, Typography, Grid, Box, Chip } from '@mui/material';
import { Thermostat, WaterDrop, AccessTime, CheckCircle } from '@mui/icons-material';
import type { Device } from '../../types';

interface StatsCardsProps {
  devices: Device[];
}

interface StatCardProps {
  title: string;
  value: string | number;
  icon: React.ReactNode;
  color: string;
  subtitle?: string;
}

function StatCard({ title, value, icon, color, subtitle }: StatCardProps) {
  return (
    <Paper
      sx={{
        p: 3,
        display: 'flex',
        alignItems: 'center',
        gap: 2,
      }}
    >
      <Box
        sx={{
          display: 'flex',
          alignItems: 'center',
          justifyContent: 'center',
          width: 56,
          height: 56,
          borderRadius: 2,
          backgroundColor: `${color}15`,
          color: color,
        }}
      >
        {icon}
      </Box>
      <Box>
        <Typography variant="body2" color="text.secondary">
          {title}
        </Typography>
        <Typography variant="h5" fontWeight="bold">
          {value}
        </Typography>
        {subtitle && (
          <Typography variant="caption" color="text.secondary">
            {subtitle}
          </Typography>
        )}
      </Box>
    </Paper>
  );
}

export default function StatsCards({ devices }: StatsCardsProps) {
  const onlineCount = devices.filter((d) => d.is_online).length;
  const offlineCount = devices.length - onlineCount;

  return (
    <Grid container spacing={3} sx={{ mb: 4 }}>
      <Grid item xs={12} sm={6} md={3}>
        <StatCard
          title="Total Devices"
          value={devices.length}
          icon={<CheckCircle />}
          color="#1976d2"
        />
      </Grid>
      <Grid item xs={12} sm={6} md={3}>
        <StatCard
          title="Online"
          value={onlineCount}
          icon={<CheckCircle />}
          color="#4caf50"
          subtitle={`${devices.length > 0 ? Math.round((onlineCount / devices.length) * 100) : 0}% of total`}
        />
      </Grid>
      <Grid item xs={12} sm={6} md={3}>
        <StatCard
          title="Offline"
          value={offlineCount}
          icon={<AccessTime />}
          color="#f44336"
        />
      </Grid>
      <Grid item xs={12} sm={6} md={3}>
        <Box sx={{ display: 'flex', gap: 1, flexWrap: 'wrap' }}>
          <Chip
            label={`${onlineCount} Online`}
            color="success"
            size="small"
            sx={{ fontWeight: 600 }}
          />
          <Chip
            label={`${offlineCount} Offline`}
            color="error"
            size="small"
            sx={{ fontWeight: 600 }}
          />
        </Box>
      </Grid>
    </Grid>
  );
}
