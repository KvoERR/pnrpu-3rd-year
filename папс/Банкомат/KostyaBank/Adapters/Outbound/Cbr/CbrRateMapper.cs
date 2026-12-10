namespace KostyaBankApp.Adapters.Outbound.Cbr;

/// <summary>
/// Anti-Corruption Layer: переводит DTO внешнего API в доменные значения.
/// Домен получает просто число рублей за единицу валюты.
/// </summary>
internal static class CbrRateMapper
{
    public static decimal ToRubPerUnit(CbrRateDto rate)
    {
        if (rate.Nominal <= 0)
            throw new FormatException($"Некорректный номинал для {rate.CharCode}");

        return rate.Value / rate.Nominal;
    }

    public static Dictionary<string, decimal> ToRubPerUnitTable(CbrDailyDto daily)
        => daily.Rates.ToDictionary(r => r.CharCode, ToRubPerUnit, StringComparer.OrdinalIgnoreCase);

    /// <summary>
    /// 1 from = rubPerFrom рублей = rubPerFrom / rubPerTo единиц to.
    /// </summary>
    public static decimal ToRate(decimal rubPerFrom, decimal rubPerTo)
        => rubPerFrom / rubPerTo;
}
