using KostyaBankApp.Application.Session;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий снятия наличных: проверка суммы, выдача из хранилища, списание с карты сеанса.
/// </summary>
public class WithdrawCashUseCase : IWithdrawCashUseCase
{
    private readonly IMoneyStorageWriter _moneyStorage;
    private readonly ICardSession _session;

    public WithdrawCashUseCase(IMoneyStorageWriter moneyStorage, ICardSession session)
    {
        _moneyStorage = moneyStorage ?? throw new ArgumentNullException(nameof(moneyStorage));
        _session = session ?? throw new ArgumentNullException(nameof(session));
    }

    public WithdrawResult Execute(decimal amount)
    {
        var card = _session.Current;
        if (card == null)
            return new WithdrawResult(false, "Сеанс не начат: вставьте карту", 0);

        if (amount <= 0)
            return new WithdrawResult(false, "Сумма должна быть больше нуля", card.Balance);

        if (amount > card.Balance)
            return new WithdrawResult(false, "Недостаточно средств на карте", card.Balance);

        if (amount != decimal.Truncate(amount))
            return new WithdrawResult(false, "Сумма должна быть кратна рублю", card.Balance);

        try
        {
            _moneyStorage.TakeMoney((int)amount);
        }
        catch (InvalidOperationException ex)
        {
            return new WithdrawResult(false, ex.Message, card.Balance);
        }

        card.Balance -= amount;
        return new WithdrawResult(true, $"Выдано {amount:C0}. Остаток на карте: {card.Balance:C0}", card.Balance);
    }
}
