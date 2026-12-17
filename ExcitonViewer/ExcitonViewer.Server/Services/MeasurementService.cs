using System.Data;
using System.Text.RegularExpressions;
using ExcitonViewer.Server.Data;
using ExcitonViewer.Server.Dtos;
using Microsoft.EntityFrameworkCore;

namespace ExcitonViewer.Server.Services;

public interface IMeasurementService
{
    Task<List<MeasurementSummaryDto>> GetMeasurementsAsync(CancellationToken ct = default);
    Task<MeasurementDetailDto?> GetMeasurementDetailAsync(int id, CancellationToken ct = default);
}

public class MeasurementService : IMeasurementService
{
    private static readonly Regex SpectralColumnRegex = new(@"^i_(\d+)$", RegexOptions.Compiled);
    private readonly AppDbContext _db;

    public MeasurementService(AppDbContext db)
    {
        _db = db;
    }

    public async Task<List<MeasurementSummaryDto>> GetMeasurementsAsync(CancellationToken ct = default)
    {
        var spectralCols = await GetSpectralColumnsAsync(ct);
        int? minWl = spectralCols.Count > 0 ? spectralCols[0].Wavelength : null;
        int? maxWl = spectralCols.Count > 0 ? spectralCols[^1].Wavelength : null;

        return await _db.Pomiary
            .AsNoTracking()
            .OrderByDescending(p => p.Timedate)
            .Select(p => new MeasurementSummaryDto(
                p.Id,
                p.Nazwa,
                p.Timedate,
                p.Voltage,
                p.TOkres,
                p.Dane.Count,
                minWl,
                maxWl
            ))
            .ToListAsync(ct);
    }

    public async Task<MeasurementDetailDto?> GetMeasurementDetailAsync(int id, CancellationToken ct = default)
    {
        var pomiar = await _db.Pomiary
            .AsNoTracking()
            .FirstOrDefaultAsync(p => p.Id == id, ct);

        if (pomiar is null)
            return null;

        var spectralCols = await GetSpectralColumnsAsync(ct);
        var wavelengths = spectralCols.Select(c => c.Wavelength).ToArray();
        var rows = new List<SpectrumRowDto>();

        var selectCols = spectralCols.Count > 0
            ? ", " + string.Join(", ", spectralCols.Select(c => $"\"{c.Name}\""))
            : string.Empty;

        var sql = $"SELECT id, delta_t, l, c, x{selectCols} FROM dane_pomiarowe WHERE pom_id = @pomId ORDER BY delta_t ASC, id ASC";

        var conn = _db.Database.GetDbConnection();
        var openedHere = conn.State != ConnectionState.Open;
        if (openedHere) await conn.OpenAsync(ct);

        try
        {
            await using var cmd = conn.CreateCommand();
            cmd.CommandText = sql;

            var param = cmd.CreateParameter();
            param.ParameterName = "pomId";
            param.Value = id;
            cmd.Parameters.Add(param);

            await using var reader = await cmd.ExecuteReaderAsync(ct);
            while (await reader.ReadAsync(ct))
            {
                var intensities = new double?[spectralCols.Count];
                for (int i = 0; i < spectralCols.Count; i++)
                {
                    var colIdx = 5 + i;
                    intensities[i] = reader.IsDBNull(colIdx) ? null : reader.GetDouble(colIdx);
                }

                rows.Add(new SpectrumRowDto(
                    Id: reader.GetInt32(0),
                    DeltaT: reader.GetDouble(1),
                    L: reader.GetDouble(2),
                    C: reader.GetDouble(3),
                    X: reader.GetDouble(4),
                    Intensities: intensities
                ));
            }
        }
        finally
        {
            if (openedHere) await conn.CloseAsync();
        }

        return new MeasurementDetailDto(
            pomiar.Id,
            pomiar.Nazwa,
            pomiar.Timedate,
            pomiar.Voltage,
            pomiar.TOkres,
            wavelengths,
            rows
        );
    }

    private async Task<List<(string Name, int Wavelength)>> GetSpectralColumnsAsync(CancellationToken ct)
    {
        var result = new List<(string Name, int Wavelength)>();
        var conn = _db.Database.GetDbConnection();
        var openedHere = conn.State != ConnectionState.Open;
        if (openedHere) await conn.OpenAsync(ct);

        try
        {
            await using var cmd = conn.CreateCommand();
            cmd.CommandText = """
                SELECT column_name
                FROM information_schema.columns
                WHERE table_schema = current_schema()
                  AND table_name = 'dane_pomiarowe'
                """;

            await using var reader = await cmd.ExecuteReaderAsync(ct);
            while (await reader.ReadAsync(ct))
            {
                var colName = reader.GetString(0);
                var match = SpectralColumnRegex.Match(colName);
                if (match.Success && int.TryParse(match.Groups[1].Value, out var wl))
                {
                    result.Add((colName, wl));
                }
            }
        }
        finally
        {
            if (openedHere) await conn.CloseAsync();
        }

        result.Sort((a, b) => a.Wavelength.CompareTo(b.Wavelength));
        return result;
    }
}
