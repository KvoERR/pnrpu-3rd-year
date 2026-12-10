using KostyaBankApp.Domain.Entities;

namespace KostyaBankApp.Application.Session;

/// <summary>
/// Текущий сеанс работы с картой. Живёт в слое Application,
/// чтобы адаптер не хранил доменную сущность и не мог её менять.
/// </summary>
public interface ICardSession
{
    Card? Current { get; }

    void Begin(Card card);

    void End();
}

/// <summary>
/// Реализация сеанса: одна карта на процесс банкомата.
/// </summary>
public class CardSession : ICardSession
{
    public Card? Current { get; private set; }

    public void Begin(Card card)
        => Current = card ?? throw new ArgumentNullException(nameof(card));

    public void End() => Current = null;
}
