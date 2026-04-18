export const formatDate = (dateString: string): string => {
  const date = new Date(dateString);
  return new Intl.DateTimeFormat('en-US', {
    year: 'numeric',
    month: 'short',
    day: 'numeric',
    hour: '2-digit',
    minute: '2-digit',
  }).format(date);
};

export const formatRelativeTime = (dateString: string): string => {
  const date = new Date(dateString);
  const now = new Date();
  const diffMs = now.getTime() - date.getTime();
  const diffSec = Math.floor(diffMs / 1000);
  const diffMin = Math.floor(diffSec / 60);
  const diffHour = Math.floor(diffMin / 60);
  const diffDay = Math.floor(diffHour / 24);

  if (diffSec < 60) return 'just now';
  if (diffMin < 60) return `${diffMin}m ago`;
  if (diffHour < 24) return `${diffHour}h ago`;
  if (diffDay < 7) return `${diffDay}d ago`;
  return formatDate(dateString);
};

export const formatTemperature = (value: number | undefined): string => {
  if (value === undefined || value === null) return '--';
  return `${value.toFixed(1)}°C`;
};

export const formatHumidity = (value: number | undefined): string => {
  if (value === undefined || value === null) return '--';
  return `${value.toFixed(1)}%`;
};

export const formatPercentage = (value: number | undefined): string => {
  if (value === undefined || value === null) return '--';
  return `${value.toFixed(0)}%`;
};

export const formatSignalStrength = (value: number | undefined): string => {
  if (value === undefined || value === null) return '--';
  return `${value} dBm`;
};
