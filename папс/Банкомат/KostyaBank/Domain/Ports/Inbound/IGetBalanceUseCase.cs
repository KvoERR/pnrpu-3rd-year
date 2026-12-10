using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: баланс карты текущего сеанса в рублях и долларах.
/// </summary>
public interface IGetBalanceUseCase
{
    Task<BalanceInfo> GetBalanceAsync(CancellationToken cancellationToken = default);
}
