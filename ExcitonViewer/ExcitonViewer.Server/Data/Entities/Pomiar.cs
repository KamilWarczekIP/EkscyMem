using System.ComponentModel.DataAnnotations;
using System.ComponentModel.DataAnnotations.Schema;

namespace ExcitonViewer.Server.Data.Entities;

[Table("pomiar")]
public class Pomiar
{
    [Key]
    [Column("id")]
    public int Id { get; set; }

    [Column("nazwa")]
    public string Nazwa { get; set; } = string.Empty;

    [Column("timedate")]
    public DateTimeOffset Timedate { get; set; }

    [Column("voltage")]
    public double Voltage { get; set; }

    [Column("t_okres")]
    public double TOkres { get; set; }

    public ICollection<DanePomiarowe> Dane { get; set; } = new List<DanePomiarowe>();
}
