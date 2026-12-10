using KostyaBankApp.Application.DTO;
using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Application.Mappers;

/// <summary>
/// Маппер между снимком сессии и DTO для адаптера.
/// </summary>
public class CardMapper
{
    public CardDto ToDto(SessionInfo session)
    {
        var masked = session.CardNumber.Length >= 4
            ? $"**** **** **** {session.CardNumber[^4..]}"
            : session.CardNumber;

        return new CardDto(session.CardNumber, masked, session.HolderName, session.Balance);
    }
}
