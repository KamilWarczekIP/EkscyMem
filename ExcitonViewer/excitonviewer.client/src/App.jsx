import { BrowserRouter, Routes, Route } from 'react-router';
import MeasurementsListPage from './pages/MeasurementsListPage';
import MeasurementDetailPage from './pages/MeasurementDetailPage';

export default function App() {
    return (
        <BrowserRouter>
            <div style={{ maxWidth: 1180, margin: '0 auto', padding: '24px 20px' }}>
                <Routes>
                    <Route path="/" element={<MeasurementsListPage />} />
                    <Route path="/measurements/:id" element={<MeasurementDetailPage />} />
                </Routes>
            </div>
        </BrowserRouter>
    );
}
