namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Количество купюр одного номинала.
/// </summary>
public sealed record NominalCount(int Nominal, int Count);

/// <summary>
/// Снимок состояния хранилища наличных для отображения.
/// </summary>
public sealed record MoneyStorageState(IReadOnlyList<NominalCount> Items, int Total);
