import { LineChart, Line, XAxis, YAxis, CartesianGrid, Tooltip, Legend, ResponsiveContainer } from 'recharts';
import { Paper, Typography, Box } from '@mui/material';
import type { Telemetry } from '../../types';
import { formatDate } from '../../utils/formatters';

interface HumidityChartProps {
  data: Telemetry[];
  height?: number;
}

export default function HumidityChart({ data, height = 300 }: HumidityChartProps) {
  const chartData = data
    .slice()
    .reverse()
    .map((reading) => ({
      time: formatDate(reading.recorded_at),
      timestamp: new Date(reading.recorded_at).getTime(),
      humidity: reading.humidity,
    }));

  if (chartData.length === 0) {
    return (
      <Paper sx={{ p: 3 }}>
        <Typography variant="h6" gutterBottom>
          Humidity History
        </Typography>
        <Box sx={{ display: 'flex', justifyContent: 'center', alignItems: 'center', height }}>
          <Typography color="text.secondary">No data available</Typography>
        </Box>
      </Paper>
    );
  }

  return (
    <Paper sx={{ p: 3 }}>
      <Typography variant="h6" gutterBottom>
        Humidity History
      </Typography>
      <ResponsiveContainer width="100%" height={height}>
        <LineChart data={chartData} margin={{ top: 5, right: 30, left: 20, bottom: 5 }}>
          <CartesianGrid strokeDasharray="3 3" stroke="#e0e0e0" />
          <XAxis
            dataKey="time"
            tick={{ fontSize: 12 }}
            tickFormatter={(value) => {
              const date = new Date(value);
              return date.toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
            }}
          />
          <YAxis
            tick={{ fontSize: 12 }}
            domain={[0, 100]}
            label={{ value: '%', angle: -90, position: 'insideLeft' }}
          />
          <Tooltip
            contentStyle={{ backgroundColor: '#fff', border: '1px solid #ccc' }}
            labelFormatter={(label) => formatDate(label)}
            formatter={(value: number) => [`${value.toFixed(1)}%`, 'Humidity']}
          />
          <Legend />
          <Line
            type="monotone"
            dataKey="humidity"
            name="Humidity"
            stroke="#2196f3"
            strokeWidth={2}
            dot={false}
            activeDot={{ r: 6 }}
          />
        </LineChart>
      </ResponsiveContainer>
    </Paper>
  );
}
