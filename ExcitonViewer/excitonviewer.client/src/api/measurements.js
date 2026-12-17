export async function fetchMeasurements() {
    const res = await fetch('/api/measurements');
    if (!res.ok) throw new Error(`Failed to load measurements (${res.status})`);
    return res.json();
}

export async function fetchMeasurementDetail(id) {
    const res = await fetch(`/api/measurements/${id}`);
    if (!res.ok) throw new Error(`Failed to load measurement #${id} (${res.status})`);
    return res.json();
}
