import { memo, useCallback, useDeferredValue, useEffect, useMemo, useState } from 'react';
import { Link, useParams } from 'react-router';
import {
    ResponsiveContainer,
    LineChart,
    Line,
    XAxis,
    YAxis,
    CartesianGrid,
    Tooltip,
    ReferenceLine,
    Legend,
} from 'recharts';
import { fetchMeasurementDetail } from '../api/measurements';

const COLOR_L = '#7c3aed';
const COLOR_C = '#d97706';
const COLOR_X = '#0891b2';

const SPECTRUM_MARGIN = { top: 10, right: 20, left: 10, bottom: 20 };
const TRACE_MARGIN = { top: 10, right: 20, left: 16, bottom: 20 };
const LCX_MARGIN = { top: 10, right: 20, left: 16, bottom: 20 };
const DOT_STYLE = { r: 3 };
const DOMAIN_DATA = ['dataMin', 'dataMax'];
const DOMAIN_AUTO = ['auto', 'auto'];
const DOMAIN_NORM = [0, 100];
const SPEC_X_LABEL = { value: 'Wavelength λ [nm]', position: 'insideBottom', offset: -10 };
const DELTA_T_LABEL = { value: 'ΔT [ms]', position: 'insideBottom', offset: -10 };

const formatAxisVal = (v) => {
    if (typeof v !== 'number' || Number.isNaN(v)) return v;
    return Math.abs(v) < 0.01 && v !== 0 ? v.toExponential(2) : Number(v.toPrecision(4));
};

const formatNormTick = (v) => `${v}%`;

const SpectrumChart = memo(function SpectrumChart({ wavelengths, activeRow, wlMin, wlMax }) {
    const spectrumData = useMemo(() => {
        if (!wavelengths || !activeRow) return [];
        const points = [];
        for (let i = 0; i < wavelengths.length; i++) {
            const wl = wavelengths[i];
            if (wl >= wlMin && wl <= wlMax) {
                points.push({ wavelength: wl, intensity: activeRow.intensities[i] });
            }
        }
        return points;
    }, [wavelengths, activeRow, wlMin, wlMax]);

    return (
        <div style={{ width: '100%', height: 320 }}>
            <ResponsiveContainer>
                <LineChart data={spectrumData} margin={SPECTRUM_MARGIN}>
                    <CartesianGrid strokeDasharray="3 3" />
                    <XAxis dataKey="wavelength" type="number" domain={DOMAIN_DATA} label={SPEC_X_LABEL} />
                    <YAxis />
                    <Tooltip />
                    <Line
                        type="linear"
                        dataKey="intensity"
                        name="Intensity"
                        stroke="#2563eb"
                        strokeWidth={2}
                        dot={false}
                        isAnimationActive={false}
                    />
                </LineChart>
            </ResponsiveContainer>
        </div>
    );
});

const IntensityTraceChart = memo(function IntensityTraceChart({
    traceData,
    traceWl,
    activeDeltaT,
    showDots,
}) {
    return (
        <div style={{ width: '100%', height: 250 }}>
            <ResponsiveContainer>
                <LineChart data={traceData} margin={TRACE_MARGIN}>
                    <CartesianGrid strokeDasharray="3 3" />
                    <XAxis dataKey="deltaT" type="number" domain={DOMAIN_DATA} label={DELTA_T_LABEL} />
                    <YAxis domain={DOMAIN_AUTO} />
                    <Tooltip />
                    {activeDeltaT != null && (
                        <ReferenceLine x={activeDeltaT} stroke="#dc2626" strokeDasharray="4 4" />
                    )}
                    <Line
                        type="linear"
                        dataKey="value"
                        name={`I_${traceWl}`}
                        stroke="#059669"
                        strokeWidth={2}
                        dot={showDots ? DOT_STYLE : false}
                        activeDot={DOT_STYLE}
                        isAnimationActive={false}
                    />
                </LineChart>
            </ResponsiveContainer>
        </div>
    );
});

const LcxTraceChart = memo(function LcxTraceChart({
    lcxData,
    showL,
    showC,
    showX,
    normalizeLcx,
    activeDeltaT,
    showDots,
}) {
    const formatLcxTooltip = useCallback(
        (value, name, item) => {
            if (value == null) return ['—', name];
            const key = item?.dataKey;
            const payload = item?.payload;
            if (normalizeLcx && payload) {
                const raw =
                    key === 'l'
                        ? `${payload.rawL.toExponential(3)} H`
                        : key === 'c'
                            ? `${payload.rawC.toExponential(3)} F`
                            : `${payload.rawX.toFixed(3)} Ω`;
                return [`${Number(value).toFixed(1)}% (${raw})`, name];
            }
            if (key === 'l' || key === 'c') {
                const unit = key === 'l' ? 'H' : 'F';
                return [`${Number(value).toExponential(3)} ${unit}`, name];
            }
            return [`${Number(value).toFixed(3)} Ω`, name];
        },
        [normalizeLcx]
    );

    const activeRefYAxisId = normalizeLcx ? 'norm' : showL ? 'l' : showC ? 'c' : 'x';
    const dotProp = showDots ? DOT_STYLE : false;

    return (
        <div style={{ width: '100%', height: 290 }}>
            <ResponsiveContainer>
                <LineChart
                    key={normalizeLcx ? 'lcx-norm' : 'lcx-raw'}
                    data={lcxData}
                    margin={LCX_MARGIN}
                >
                    <CartesianGrid strokeDasharray="3 3" />
                    <XAxis dataKey="deltaT" type="number" domain={DOMAIN_DATA} label={DELTA_T_LABEL} />

                    {normalizeLcx ? (
                        <YAxis yAxisId="norm" domain={DOMAIN_NORM} tickFormatter={formatNormTick} width={54} />
                    ) : (
                        <>
                            <YAxis
                                yAxisId="l"
                                orientation="left"
                                hide={!showL}
                                stroke={COLOR_L}
                                domain={DOMAIN_AUTO}
                                tickFormatter={formatAxisVal}
                                width={72}
                            />
                            <YAxis
                                yAxisId="c"
                                orientation="right"
                                hide={!showC}
                                stroke={COLOR_C}
                                domain={DOMAIN_AUTO}
                                tickFormatter={formatAxisVal}
                                width={72}
                            />
                            <YAxis
                                yAxisId="x"
                                orientation="right"
                                hide={!showX}
                                stroke={COLOR_X}
                                domain={DOMAIN_AUTO}
                                tickFormatter={formatAxisVal}
                                width={64}
                            />
                        </>
                    )}

                    <Tooltip formatter={formatLcxTooltip} />
                    <Legend />
                    {activeDeltaT != null && (
                        <ReferenceLine
                            x={activeDeltaT}
                            yAxisId={activeRefYAxisId}
                            stroke="#dc2626"
                            strokeDasharray="4 4"
                        />
                    )}

                    {showL && (
                        <Line
                            yAxisId={normalizeLcx ? 'norm' : 'l'}
                            type="linear"
                            dataKey="l"
                            name="L [H]"
                            stroke={COLOR_L}
                            strokeWidth={2}
                            dot={dotProp}
                            activeDot={DOT_STYLE}
                            isAnimationActive={false}
                        />
                    )}
                    {showC && (
                        <Line
                            yAxisId={normalizeLcx ? 'norm' : 'c'}
                            type="linear"
                            dataKey="c"
                            name="C [F]"
                            stroke={COLOR_C}
                            strokeWidth={2}
                            dot={dotProp}
                            activeDot={DOT_STYLE}
                            isAnimationActive={false}
                        />
                    )}
                    {showX && (
                        <Line
                            yAxisId={normalizeLcx ? 'norm' : 'x'}
                            type="linear"
                            dataKey="x"
                            name="X [Ω]"
                            stroke={COLOR_X}
                            strokeWidth={2}
                            dot={dotProp}
                            activeDot={DOT_STYLE}
                            isAnimationActive={false}
                        />
                    )}
                </LineChart>
            </ResponsiveContainer>
        </div>
    );
});

const DataTable = memo(function DataTable({ rows, selectedIdx, traceWl, traceWlIndex, onSelect }) {
    return (
        <div style={{ overflowX: 'auto', maxHeight: 360, overflowY: 'auto' }}>
            <table style={{ width: '100%', borderCollapse: 'collapse' }}>
                <thead style={{ position: 'sticky', top: 0, background: '#f3f4f6' }}>
                    <tr style={{ textAlign: 'left' }}>
                        <th style={th}>ID</th>
                        <th style={th}>ΔT [ms]</th>
                        <th style={th}>L [H]</th>
                        <th style={th}>C [F]</th>
                        <th style={th}>X [Ω]</th>
                        <th style={th}>I_{traceWl}</th>
                    </tr>
                </thead>
                <tbody>
                    {rows.map((r, idx) => (
                        <tr
                            key={r.id}
                            onClick={() => onSelect(idx)}
                            style={{
                                cursor: 'pointer',
                                background: idx === selectedIdx ? '#dbeafe' : 'transparent',
                                borderBottom: '1px solid #e5e7eb',
                            }}
                        >
                            <td style={td}>{r.id}</td>
                            <td style={td}>{r.deltaT.toFixed(1)}</td>
                            <td style={td}>{r.l.toExponential(3)}</td>
                            <td style={td}>{r.c.toExponential(3)}</td>
                            <td style={td}>{r.x.toFixed(3)}</td>
                            <td style={td}>
                                {traceWlIndex >= 0 && r.intensities[traceWlIndex] != null
                                    ? r.intensities[traceWlIndex].toFixed(2)
                                    : '—'}
                            </td>
                        </tr>
                    ))}
                </tbody>
            </table>
        </div>
    );
});

export default function MeasurementDetailPage() {
    const { id } = useParams();
    const [detail, setDetail] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState('');

    const [selectedIdx, setSelectedIdx] = useState(0);
    const deferredIdx = useDeferredValue(selectedIdx);

    const [wlMin, setWlMin] = useState(350);
    const [wlMax, setWlMax] = useState(850);
    const [traceWl, setTraceWl] = useState(580);

    const [showL, setShowL] = useState(true);
    const [showC, setShowC] = useState(true);
    const [showX, setShowX] = useState(true);
    const [normalizeLcx, setNormalizeLcx] = useState(false);

    const handleSelectRow = useCallback((idx) => setSelectedIdx(idx), []);

    useEffect(() => {
        setLoading(true);
        setError('');
        fetchMeasurementDetail(id)
            .then((data) => {
                setDetail(data);
                setSelectedIdx(0);
                if (data.wavelengths.length > 0) {
                    setWlMin(data.wavelengths[0]);
                    setWlMax(data.wavelengths[data.wavelengths.length - 1]);
                    setTraceWl(
                        data.wavelengths.includes(580)
                            ? 580
                            : data.wavelengths[Math.floor(data.wavelengths.length / 2)]
                    );
                }
            })
            .catch((err) => setError(err.message))
            .finally(() => setLoading(false));
    }, [id]);

    const activeRow = detail?.rows?.[selectedIdx] ?? null;
    const deferredRow = detail?.rows?.[deferredIdx] ?? null;
    const showDots = (detail?.rows?.length ?? 0) <= 60;

    const traceWlIndex = useMemo(() => {
        if (!detail) return -1;
        return detail.wavelengths.indexOf(Number(traceWl));
    }, [detail, traceWl]);

    const intensityTraceData = useMemo(() => {
        if (!detail) return [];
        return detail.rows.map((r) => ({
            deltaT: r.deltaT,
            value: traceWlIndex >= 0 ? r.intensities[traceWlIndex] : null,
        }));
    }, [detail, traceWlIndex]);

    const lcxData = useMemo(() => {
        if (!detail || detail.rows.length === 0) return [];

        const getRange = (key) => {
            const vals = detail.rows.map((r) => r[key]).filter((v) => v != null);
            return { min: Math.min(...vals), max: Math.max(...vals) };
        };
        const norm = (val, range) => {
            if (val == null) return null;
            const span = range.max - range.min;
            return span === 0 ? 50 : ((val - range.min) / span) * 100;
        };

        const rL = getRange('l');
        const rC = getRange('c');
        const rX = getRange('x');

        return detail.rows.map((r) => ({
            deltaT: r.deltaT,
            rawL: r.l,
            rawC: r.c,
            rawX: r.x,
            l: normalizeLcx ? norm(r.l, rL) : r.l,
            c: normalizeLcx ? norm(r.c, rC) : r.c,
            x: normalizeLcx ? norm(r.x, rX) : r.x,
        }));
    }, [detail, normalizeLcx]);

    if (loading) return <p>Loading measurement #{id}...</p>;
    if (error) return <p style={{ color: '#b91c1c' }}>{error}</p>;
    if (!detail) return <p>Measurement not found.</p>;

    const anyLcxVisible = showL || showC || showX;

    return (
        <main>
            <Link to="/" style={{ color: '#2563eb', textDecoration: 'none' }}>← Back to list</Link>
            <h1 style={{ marginBottom: 4 }}>{detail.nazwa}</h1>
            <p style={{ color: '#4b5563', marginTop: 0 }}>
                {new Date(detail.timedate).toLocaleString()} · U = {detail.voltage} V · T = {detail.tOkres} ms ·{' '}
                {detail.rows.length} samples
            </p>

            <section style={card}>
                <div style={headerRow}>
                    <h2 style={{ margin: 0 }}>Spectrum at ΔT = {activeRow ? `${activeRow.deltaT.toFixed(1)} ms` : '—'}</h2>
                    <div style={{ display: 'flex', gap: 8, alignItems: 'center', fontSize: 14 }}>
                        <label>
                            λ min{' '}
                            <input
                                type="number"
                                value={wlMin}
                                onChange={(e) => setWlMin(Number(e.target.value))}
                                style={{ width: 68 }}
                            />
                        </label>
                        <label>
                            λ max{' '}
                            <input
                                type="number"
                                value={wlMax}
                                onChange={(e) => setWlMax(Number(e.target.value))}
                                style={{ width: 68 }}
                            />
                        </label>
                    </div>
                </div>

                {activeRow && (
                    <div style={{ margin: '12px 0', display: 'flex', gap: 12, alignItems: 'center' }}>
                        <button onClick={() => setSelectedIdx((i) => Math.max(0, i - 1))} disabled={selectedIdx === 0}>
                            Prev
                        </button>
                        <input
                            type="range"
                            min={0}
                            max={detail.rows.length - 1}
                            value={selectedIdx}
                            onChange={(e) => setSelectedIdx(Number(e.target.value))}
                            style={{ flex: 1 }}
                        />
                        <button
                            onClick={() => setSelectedIdx((i) => Math.min(detail.rows.length - 1, i + 1))}
                            disabled={selectedIdx === detail.rows.length - 1}
                        >
                            Next
                        </button>
                    </div>
                )}

                <SpectrumChart
                    wavelengths={detail.wavelengths}
                    activeRow={deferredRow}
                    wlMin={wlMin}
                    wlMax={wlMax}
                />
            </section>

            <section style={card}>
                <div style={{ ...headerRow, marginBottom: 8 }}>
                    <h2 style={{ margin: 0 }}>I_{traceWl} vs. ΔT</h2>
                    <select value={traceWl} onChange={(e) => setTraceWl(Number(e.target.value))}>
                        {detail.wavelengths.map((wl) => (
                            <option key={wl} value={wl}>I_{wl} ({wl} nm)</option>
                        ))}
                    </select>
                </div>

                <IntensityTraceChart
                    traceData={intensityTraceData}
                    traceWl={traceWl}
                    activeDeltaT={deferredRow?.deltaT ?? null}
                    showDots={showDots}
                />
            </section>

            <section style={card}>
                <div style={{ ...headerRow, marginBottom: 12 }}>
                    <h2 style={{ margin: 0 }}>RLC Parameters (L, C, X) vs. ΔT</h2>
                    <div style={{ display: 'flex', flexWrap: 'wrap', gap: 8, alignItems: 'center', fontSize: 14 }}>
                        <label style={pillStyle(showL, COLOR_L)}>
                            <input type="checkbox" checked={showL} onChange={(e) => setShowL(e.target.checked)} />
                            L [H]
                        </label>
                        <label style={pillStyle(showC, COLOR_C)}>
                            <input type="checkbox" checked={showC} onChange={(e) => setShowC(e.target.checked)} />
                            C [F]
                        </label>
                        <label style={pillStyle(showX, COLOR_X)}>
                            <input type="checkbox" checked={showX} onChange={(e) => setShowX(e.target.checked)} />
                            X [Ω]
                        </label>
                        <label style={{ display: 'inline-flex', alignItems: 'center', gap: 6, marginLeft: 8, cursor: 'pointer' }}>
                            <input
                                type="checkbox"
                                checked={normalizeLcx}
                                onChange={(e) => setNormalizeLcx(e.target.checked)}
                            />
                            Normalize (0–100%)
                        </label>
                    </div>
                </div>

                {!anyLcxVisible ? (
                    <p style={{ color: '#6b7280', textAlign: 'center', padding: '48px 0' }}>
                        Toggle at least one of L, C, or X to display the chart.
                    </p>
                ) : (
                    <LcxTraceChart
                        lcxData={lcxData}
                        showL={showL}
                        showC={showC}
                        showX={showX}
                        normalizeLcx={normalizeLcx}
                        activeDeltaT={deferredRow?.deltaT ?? null}
                        showDots={showDots}
                    />
                )}
            </section>

            <section style={card}>
                <h2 style={{ marginTop: 0 }}>Measurement Data Table</h2>
                <DataTable
                    rows={detail.rows}
                    selectedIdx={deferredIdx}
                    traceWl={traceWl}
                    traceWlIndex={traceWlIndex}
                    onSelect={handleSelectRow}
                />
            </section>
        </main>
    );
}

const card = { border: '1px solid #e5e7eb', borderRadius: 8, padding: 16, marginTop: 18, background: '#fff' };
const headerRow = { display: 'flex', flexWrap: 'wrap', gap: 12, justifyContent: 'space-between', alignItems: 'center' };
const th = { padding: '8px 10px', borderBottom: '2px solid #d1d5db' };
const td = { padding: '8px 10px' };

const pillStyle = (active, color) => ({
    display: 'inline-flex',
    alignItems: 'center',
    gap: 6,
    padding: '4px 10px',
    borderRadius: 999,
    border: `1px solid ${active ? color : '#d1d5db'}`,
    background: active ? `${color}15` : '#fff',
    color: active ? color : '#6b7280',
    fontWeight: active ? 600 : 400,
    cursor: 'pointer',
});
