namespace KostyaBankApp.Application;

/// <summary>
/// Валидатор номера карты и PIN-кода.
/// Отвечает только за форматную проверку (SRP).
/// </summary>
public interface ICardValidator
{
    ValidationResult ValidateCardNumber(string cardNumber);
    ValidationResult ValidatePin(string pinCode);
}
