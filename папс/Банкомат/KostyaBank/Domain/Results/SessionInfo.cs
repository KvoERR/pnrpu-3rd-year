namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Снимок авторизованной карты для адаптера: без PIN-кода и без ссылки на сущность.
/// </summary>
public sealed record SessionInfo(string CardNumber, string HolderName, decimal Balance);
