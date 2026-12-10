using KostyaBankApp.Domain.Entities;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий сервисного управления хранилищем заблокированных карт.
/// </summary>
public class ManageCardStorageUseCase : IManageCardStorageUseCase
{
    private readonly ICardStorageRepository _storage;

    public ManageCardStorageUseCase(ICardStorageRepository storage)
    {
        _storage = storage ?? throw new ArgumentNullException(nameof(storage));
    }

    public IReadOnlyList<Card> GetCards() => _storage.Cards.ToList();

    public bool Remove(string cardNumber) => _storage.RemoveCard(cardNumber);

    public void Clear() => _storage.Clear();
}
