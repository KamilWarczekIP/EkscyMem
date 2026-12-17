namespace ExcitonViewer.Server.Dtos;

public record MeasurementSummaryDto(
    int Id,
    string Nazwa,
    DateTimeOffset Timedate,
    double Voltage,
    double TOkres,
    int SampleCount,
    int? MinWavelength,
    int? MaxWavelength
);

public record SpectrumRowDto(
    int Id,
    double DeltaT,
    double L,
    double C,
    double X,
    double?[] Intensities
);

public record MeasurementDetailDto(
    int Id,
    string Nazwa,
    DateTimeOffset Timedate,
    double Voltage,
    double TOkres,
    int[] Wavelengths,
    List<SpectrumRowDto> Rows
);
