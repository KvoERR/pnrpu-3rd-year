using KostyaBankApp.Domain.Entities;

namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: сервисное управление хранилищем заблокированных карт.
/// </summary>
public interface IManageCardStorageUseCase
{
    IReadOnlyList<Card> GetCards();

    bool Remove(string cardNumber);

    void Clear();
}
