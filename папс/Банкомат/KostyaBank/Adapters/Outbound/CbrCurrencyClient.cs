using System.Globalization;
using System.Xml;
using System.Xml.Linq;

using KostyaBankApp.Adapters.Outbound.Cbr;
using KostyaBankApp.Domain.Exceptions;
using KostyaBankApp.Domain.Ports.Outbound;

namespace KostyaBankApp.Adapters.Outbound;

/// <summary>
/// Внешний API ЦБ РФ (XML_daily.asp), база источника — рубль.
/// Отвечает за HTTP, разбор ответа в DTO и перевод ошибок в доменное исключение.
/// </summary>
public class CbrCurrencyClient : ICurrencyProvider
{
    private const string Url = "https://www.cbr.ru/scripts/XML_daily.asp";
    private static readonly TimeSpan CacheTtl = TimeSpan.FromMinutes(10);

    private readonly HttpClient _http;
    private Dictionary<string, decimal>? _cache;
    private DateTime _cacheTime;

    public CbrCurrencyClient(HttpClient http)
    {
        _http = http ?? throw new ArgumentNullException(nameof(http));
    }

    public async Task<decimal?> GetRateAsync(string from, string to, CancellationToken cancellationToken = default)
    {
        if (string.Equals(from, to, StringComparison.OrdinalIgnoreCase))
            return 1m;

        var rates = await GetRatesAsync(cancellationToken);

        var rubPerFrom = RubPerUnit(rates, from);
        var rubPerTo = RubPerUnit(rates, to);

        return CbrRateMapper.ToRate(rubPerFrom, rubPerTo);
    }

    private static decimal RubPerUnit(IReadOnlyDictionary<string, decimal> rates, string code)
    {
        if (string.Equals(code, "RUB", StringComparison.OrdinalIgnoreCase))
            return 1m;

        if (!rates.TryGetValue(code, out var value))
            throw new CurrencyRateUnavailableException(
                CurrencyRateErrorKind.InvalidResponse, $"Валюта {code} отсутствует в ответе ЦБ РФ");

        return value;
    }

    private async Task<Dictionary<string, decimal>> GetRatesAsync(CancellationToken cancellationToken)
    {
        if (_cache != null && DateTime.UtcNow - _cacheTime < CacheTtl)
            return _cache;

        var dto = await LoadAsync(cancellationToken);
        var rates = CbrRateMapper.ToRubPerUnitTable(dto);

        _cache = rates;
        _cacheTime = DateTime.UtcNow;
        return rates;
    }

    private async Task<CbrDailyDto> LoadAsync(CancellationToken cancellationToken)
    {
        HttpResponseMessage response;

        try
        {
            response = await _http.GetAsync(Url, cancellationToken);
        }
        catch (OperationCanceledException) when (cancellationToken.IsCancellationRequested)
        {
            throw;
        }
        catch (OperationCanceledException ex)
        {
            throw new CurrencyRateUnavailableException(
                CurrencyRateErrorKind.Unavailable, "Таймаут при запросе курса ЦБ РФ", ex);
        }
        catch (HttpRequestException ex)
        {
            throw new CurrencyRateUnavailableException(
                CurrencyRateErrorKind.Unavailable, "Сеть недоступна при запросе курса ЦБ РФ", ex);
        }

        using (response)
        {
            var status = (int)response.StatusCode;

            if (status >= 500)
                throw new CurrencyRateUnavailableException(
                    CurrencyRateErrorKind.Unavailable, $"API ЦБ РФ вернул {status}");

            if (status == 429)
                throw new CurrencyRateUnavailableException(
                    CurrencyRateErrorKind.Unavailable, "API ЦБ РФ ограничил частоту запросов (429)");

            if (status >= 400)
                throw new CurrencyRateUnavailableException(
                    CurrencyRateErrorKind.ClientError, $"API ЦБ РФ отклонил запрос: {status}");

            var bytes = await response.Content.ReadAsByteArrayAsync(cancellationToken);

            // Файл ЦБ в windows-1251; кириллица не нужна, коды и числа — ASCII,
            // поэтому читаем как Latin1 и не тянем провайдер кодовых страниц.
            var text = System.Text.Encoding.Latin1.GetString(bytes);
            return ParseDaily(text);
        }
    }

    private static CbrDailyDto ParseDaily(string xml)
    {
        try
        {
            var doc = XDocument.Parse(xml);

            var rates = doc.Root!
                .Elements("Valute")
                .Select(v => new CbrRateDto(
                    (string?)v.Element("CharCode") ?? string.Empty,
                    ParseDecimal((string?)v.Element("Value")),
                    ParseDecimal((string?)v.Element("Nominal"))))
                .Where(r => r.CharCode.Length > 0)
                .ToList();

            if (rates.Count == 0)
                throw new CurrencyRateUnavailableException(
                    CurrencyRateErrorKind.InvalidResponse, "Ответ ЦБ РФ не содержит валют");

            return new CbrDailyDto(DateOnly.MinValue, rates);
        }
        catch (CurrencyRateUnavailableException)
        {
            throw;
        }
        catch (Exception ex) when (ex is XmlException or FormatException or InvalidOperationException or NullReferenceException)
        {
            throw new CurrencyRateUnavailableException(
                CurrencyRateErrorKind.InvalidResponse, "Ответ ЦБ РФ не соответствует ожидаемому контракту", ex);
        }
    }

    private static decimal ParseDecimal(string? raw)
        => decimal.Parse((raw ?? string.Empty).Replace(',', '.'), CultureInfo.InvariantCulture);
}
