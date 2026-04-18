import { Routes, Route } from 'react-router-dom';
import MainLayout from './components/layout/MainLayout';
import Dashboard from './pages/Dashboard';
import Devices from './pages/Devices';
import Statistics from './pages/Statistics';

export default function App() {
  return (
    <MainLayout>
      <Routes>
        <Route path="/" element={<Dashboard />} />
        <Route path="/devices" element={<Devices />} />
        <Route path="/statistics" element={<Statistics />} />
      </Routes>
    </MainLayout>
  );
}
