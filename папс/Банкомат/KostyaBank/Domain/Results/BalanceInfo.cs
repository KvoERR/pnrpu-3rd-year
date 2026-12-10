namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Баланс карты в рублях и, если курс получен, в долларах.
/// UsdRate — сколько долларов стоит один рубль (для подписи «₽/$» берите 1 / UsdRate).
/// </summary>
public sealed record BalanceInfo(decimal Rub, decimal? Usd, decimal? UsdRate);
