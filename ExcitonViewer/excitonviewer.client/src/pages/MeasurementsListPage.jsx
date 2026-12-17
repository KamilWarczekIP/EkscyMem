import { useEffect, useState } from 'react';
import { useNavigate } from 'react-router';
import { fetchMeasurements } from '../api/measurements';

export default function MeasurementsListPage() {
    const [items, setItems] = useState([]);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState('');
    const navigate = useNavigate();

    useEffect(() => {
        fetchMeasurements()
            .then(setItems)
            .catch((err) => setError(err.message))
            .finally(() => setLoading(false));
    }, []);

    if (loading) return <p>Loading measurements...</p>;
    if (error) return <p style={{ color: '#b91c1c' }}>{error}</p>;

    return (
        <main>
            <h1 style={{ marginTop: 0 }}>Exciton Measurements</h1>
            <p style={{ color: '#4b5563', marginTop: -8 }}>
                Click any row to inspect spectra, RLC traces, and tabular data.
            </p>

            <div style={{ overflowX: 'auto', background: '#fff', border: '1px solid #e5e7eb', borderRadius: 8 }}>
                <table style={{ width: '100%', borderCollapse: 'collapse' }}>
                    <thead>
                        <tr style={{ background: '#f3f4f6', textAlign: 'left' }}>
                            <th style={th}>ID</th>
                            <th style={th}>Name</th>
                            <th style={th}>Date / Time</th>
                            <th style={th}>Voltage [V]</th>
                            <th style={th}>Period T [ms]</th>
                            <th style={th}>Samples</th>
                            <th style={th}>Wavelength Range</th>
                        </tr>
                    </thead>
                    <tbody>
                        {items.map((m) => (
                            <tr
                                key={m.id}
                                onClick={() => navigate(`/measurements/${m.id}`)}
                                style={{ cursor: 'pointer', borderBottom: '1px solid #e5e7eb' }}
                            >
                                <td style={td}>{m.id}</td>
                                <td style={{ ...td, fontWeight: 600 }}>{m.nazwa}</td>
                                <td style={td}>{new Date(m.timedate).toLocaleString()}</td>
                                <td style={td}>{m.voltage.toFixed(2)}</td>
                                <td style={td}>{m.tOkres.toFixed(1)}</td>
                                <td style={td}>{m.sampleCount}</td>
                                <td style={td}>
                                    {m.minWavelength != null && m.maxWavelength != null
                                        ? `${m.minWavelength}–${m.maxWavelength} nm`
                                        : '-'}
                                </td>
                            </tr>
                        ))}
                    </tbody>
                </table>
            </div>
        </main>
    );
}

const th = { padding: '10px 12px', borderBottom: '2px solid #d1d5db' };
const td = { padding: '10px 12px' };
