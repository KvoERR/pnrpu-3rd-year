using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: вход по карте и PIN-коду.
/// </summary>
public interface IAuthenticateCardUseCase
{
    AuthResult Authenticate(string cardNumber, string pinCode);

    bool IsCardBlocked(string cardNumber);

    void EndSession();
}
