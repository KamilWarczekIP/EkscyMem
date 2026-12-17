using ExcitonViewer.Server.Data.Entities;
using Microsoft.EntityFrameworkCore;

namespace ExcitonViewer.Server.Data;

public class AppDbContext : DbContext
{
    public AppDbContext(DbContextOptions<AppDbContext> options) : base(options) { }

    public DbSet<Pomiar> Pomiary => Set<Pomiar>();
    public DbSet<DanePomiarowe> DanePomiarowe => Set<DanePomiarowe>();

    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        modelBuilder.Entity<DanePomiarowe>()
            .HasOne(d => d.Pomiar)
            .WithMany(p => p.Dane)
            .HasForeignKey(d => d.PomId)
            .OnDelete(DeleteBehavior.Cascade);
    }
}
