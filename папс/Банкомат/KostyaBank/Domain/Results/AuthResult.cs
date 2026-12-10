namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Результат попытки аутентификации карты. Наружу отдаёт только снимок сессии,
/// а не доменную сущность, и не содержит текстов, специфичных для конкретного UI.
/// </summary>
public sealed class AuthResult
{
    public bool Success { get; init; }
    public SessionInfo? Session { get; init; }
    public string? ErrorMessage { get; init; }
    public bool CardWasBlocked { get; init; }

    private AuthResult(bool success, SessionInfo? session = null, string? errorMessage = null, bool cardWasBlocked = false)
    {
        Success = success;
        Session = session;
        ErrorMessage = errorMessage;
        CardWasBlocked = cardWasBlocked;
    }

    public static AuthResult Ok(SessionInfo session) => new(true, session);

    public static AuthResult Error(string error) => new(false, null, error);

    public static AuthResult CardBlocked() => new(false, null, "Карта заблокирована", true);
}
