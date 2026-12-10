using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: выдача наличных в рамках текущего сеанса.
/// </summary>
public interface IWithdrawCashUseCase
{
    WithdrawResult Execute(decimal amount);
}
