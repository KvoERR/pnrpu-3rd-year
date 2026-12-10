using KostyaBankApp.Domain.Entities;

namespace KostyaBankApp.Domain.Ports.Outbound;

/// <summary>
/// Чтение хранилища заблокированных карт.
/// </summary>
public interface ICardStorageReader
{
    int Count { get; }
    IEnumerable<Card> Cards { get; }
    Card? GetCardByNumber(string cardNumber);
}

/// <summary>
/// Запись в хранилище заблокированных карт.
/// </summary>
public interface ICardStorageWriter
{
    bool AddCard(Card card);
    bool RemoveCard(string cardNumber);
    void Clear();
}

/// <summary>
/// Объединённый порт хранилища заблокированных карт.
/// </summary>
public interface ICardStorageRepository : ICardStorageReader, ICardStorageWriter { }
