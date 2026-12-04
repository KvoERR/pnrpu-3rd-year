namespace KostyaBankApp.Application;

/// <summary>
/// Сервис аутентификации карт.
/// Отвечает только за проверку PIN и блокировку после 3 неудачных попыток.
/// </summary>
public interface ICardAuthService
{
    AuthResult Authenticate(string cardNumber, string pinCode);
    bool IsCardBlocked(string cardNumber);
}
