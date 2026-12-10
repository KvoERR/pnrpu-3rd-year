namespace KostyaBankApp.Domain.Exceptions;

/// <summary>
/// Причина отказа внешнего источника курсов.
/// </summary>
public enum CurrencyRateErrorKind
{
    /// <summary>Сеть, таймаут или 5xx — имеет смысл повторить.</summary>
    Unavailable,

    /// <summary>4xx — повтор не поможет, проблема в запросе или доступе.</summary>
    ClientError,

    /// <summary>Ответ пришёл, но не соответствует ожидаемому контракту.</summary>
    InvalidResponse
}

/// <summary>
/// Доменное исключение: курс получить не удалось.
/// Адаптер переводит в него HTTP-ошибки, чтобы ядро не знало про статусы и XML.
/// </summary>
public sealed class CurrencyRateUnavailableException : Exception
{
    public CurrencyRateUnavailableException(CurrencyRateErrorKind kind, string message, Exception? innerException = null)
        : base(message, innerException)
    {
        Kind = kind;
    }

    public CurrencyRateErrorKind Kind { get; }

    public bool IsTransient => Kind == CurrencyRateErrorKind.Unavailable;
}
