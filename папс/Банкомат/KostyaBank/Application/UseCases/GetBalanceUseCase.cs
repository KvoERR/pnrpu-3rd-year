using KostyaBankApp.Application.Session;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий баланса: рубли из сеанса, доллары — по курсу ЦБ.
/// Если курс недоступен, возвращает только рублёвый баланс, а не ошибку.
/// </summary>
public class GetBalanceUseCase : IGetBalanceUseCase
{
    private readonly ICardSession _session;
    private readonly ICurrencyProvider _currency;

    public GetBalanceUseCase(ICardSession session, ICurrencyProvider currency)
    {
        _session = session ?? throw new ArgumentNullException(nameof(session));
        _currency = currency ?? throw new ArgumentNullException(nameof(currency));
    }

    public async Task<BalanceInfo> GetBalanceAsync(CancellationToken cancellationToken = default)
    {
        var card = _session.Current
            ?? throw new InvalidOperationException("Сеанс не начат: вставьте карту");

        try
        {
            var rate = await _currency.GetRateAsync("RUB", "USD", cancellationToken);

            if (rate is null)
                return new BalanceInfo(card.Balance, null, null);

            return new BalanceInfo(card.Balance, Math.Round(card.Balance * rate.Value, 2), rate.Value);
        }
        catch (OperationCanceledException)
        {
            throw;
        }
        catch (Exception)
        {
            return new BalanceInfo(card.Balance, null, null);
        }
    }
}
