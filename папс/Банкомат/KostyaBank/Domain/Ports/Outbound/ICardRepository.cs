using KostyaBankApp.Domain.Entities;

namespace KostyaBankApp.Domain.Ports.Outbound;

/// <summary>
/// Исходящий порт: поиск карты в основной базе.
/// </summary>
public interface ICardRepository
{
    Card? GetCardByNumber(string cardNumber);
}
