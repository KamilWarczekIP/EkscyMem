using ExcitonViewer.Server.Dtos;
using ExcitonViewer.Server.Services;
using Microsoft.AspNetCore.Mvc;

namespace ExcitonViewer.Server.Controllers;

[ApiController]
[Route("api/[controller]")]
public class MeasurementsController : ControllerBase
{
    private readonly IMeasurementService _service;

    public MeasurementsController(IMeasurementService service)
    {
        _service = service;
    }

    [HttpGet]
    public async Task<ActionResult<List<MeasurementSummaryDto>>> GetAll(CancellationToken ct)
    {
        return Ok(await _service.GetMeasurementsAsync(ct));
    }

    [HttpGet("{id:int}")]
    public async Task<ActionResult<MeasurementDetailDto>> GetById(int id, CancellationToken ct)
    {
        var detail = await _service.GetMeasurementDetailAsync(id, ct);
        return detail is null ? NotFound() : Ok(detail);
    }
}
