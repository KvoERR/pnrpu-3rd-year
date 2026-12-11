using KostyaBankApp.Application.DTO;
using KostyaBankApp.Domain.Entities;
using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Application.Mappers;

/// <summary>
/// Маппер между доменными данными и DTO для адаптера.
/// </summary>
public class CardMapper
{
    public CardDto ToDto(SessionInfo session)
        => Build(session.CardNumber, session.HolderName, session.Balance);

    public CardDto ToDto(Card card)
        => Build(card.CardNumber, card.HolderName, card.Balance);

    private static CardDto Build(string cardNumber, string holderName, decimal balance)
        => new(cardNumber, Mask(cardNumber), holderName, balance);

    private static string Mask(string cardNumber)
        => cardNumber.Length >= 4
            ? $"**** **** **** {cardNumber[^4..]}"
            : cardNumber;
}
