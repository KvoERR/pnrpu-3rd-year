namespace KostyaBankApp.Adapters.Outbound.Cbr;

/// <summary>
/// DTO внешнего API ЦБ РФ. Живёт только в адаптере:
/// Domain и Application про эти типы не знают.
/// </summary>
internal sealed record CbrRateDto(string CharCode, decimal Value, decimal Nominal);

/// <summary>
/// Ответ XML_daily.asp, разобранный в DTO.
/// </summary>
internal sealed record CbrDailyDto(DateOnly Date, IReadOnlyList<CbrRateDto> Rates);
