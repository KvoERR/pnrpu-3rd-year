namespace KostyaBankApp.Domain.Ports.Outbound;

/// <summary>
/// Исходящий порт: курс обмена валют.
/// </summary>
public interface ICurrencyProvider
{
    /// <summary>
    /// Курс пересчёта: сколько единиц <paramref name="to"/> стоит одна единица <paramref name="from"/>.
    /// null — курс получить не удалось, вызывающий код работает без конвертации.
    /// </summary>
    Task<decimal?> GetRateAsync(string from, string to, CancellationToken cancellationToken = default);
}
