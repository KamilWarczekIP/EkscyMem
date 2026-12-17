using System.ComponentModel.DataAnnotations;
using System.ComponentModel.DataAnnotations.Schema;

namespace ExcitonViewer.Server.Data.Entities;

[Table("dane_pomiarowe")]
public class DanePomiarowe
{
    [Key]
    [Column("id")]
    public int Id { get; set; }

    [Column("delta_t")]
    public double DeltaT { get; set; }

    [Column("pom_id")]
    public int PomId { get; set; }

    [Column("l")]
    public double L { get; set; }

    [Column("c")]
    public double C { get; set; }

    [Column("x")]
    public double X { get; set; }

    public Pomiar Pomiar { get; set; } = null!;
}
