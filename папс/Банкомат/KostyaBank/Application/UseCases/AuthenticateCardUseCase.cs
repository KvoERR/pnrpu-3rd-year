using KostyaBankApp.Application.Session;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Results;
using KostyaBankApp.Domain.Services;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий входа: проверка формата, блокировки и PIN.
/// Три неверных PIN подряд блокируют карту и помещают её в хранилище.
/// </summary>
public class AuthenticateCardUseCase : IAuthenticateCardUseCase
{
    private const int MaxAttempts = 3;

    private readonly ICardRepository _cardRepository;
    private readonly ICardStorageRepository _cardStorage;
    private readonly ICardValidator _cardValidator;
    private readonly ICardSession _session;
    private readonly Dictionary<string, int> _failedAttempts = new();

    public AuthenticateCardUseCase(
        ICardRepository cardRepository,
        ICardStorageRepository cardStorage,
        ICardValidator cardValidator,
        ICardSession session)
    {
        _cardRepository = cardRepository ?? throw new ArgumentNullException(nameof(cardRepository));
        _cardStorage = cardStorage ?? throw new ArgumentNullException(nameof(cardStorage));
        _cardValidator = cardValidator ?? throw new ArgumentNullException(nameof(cardValidator));
        _session = session ?? throw new ArgumentNullException(nameof(session));
    }

    public bool IsCardBlocked(string cardNumber)
        => _cardStorage.GetCardByNumber(cardNumber) != null;

    public void EndSession() => _session.End();

    public AuthResult Authenticate(string cardNumber, string pinCode)
    {
        var cardValidation = _cardValidator.ValidateCardNumber(cardNumber);
        if (!cardValidation.IsValid)
            return AuthResult.Error(cardValidation.ErrorMessage!);

        var pinValidation = _cardValidator.ValidatePin(pinCode);
        if (!pinValidation.IsValid)
            return AuthResult.Error(pinValidation.ErrorMessage!);

        if (IsCardBlocked(cardNumber))
            return AuthResult.CardBlocked();

        var card = _cardRepository.GetCardByNumber(cardNumber);
        if (card == null)
            return AuthResult.Error("Карта не найдена в базе");

        if (card.PinCode != pinCode)
        {
            if (!_failedAttempts.ContainsKey(cardNumber))
                _failedAttempts[cardNumber] = 0;

            _failedAttempts[cardNumber]++;
            var remaining = MaxAttempts - _failedAttempts[cardNumber];

            if (_failedAttempts[cardNumber] >= MaxAttempts)
            {
                _cardStorage.AddCard(card);
                _failedAttempts.Remove(cardNumber);
                return AuthResult.Error(
                    $"Карта заблокирована после {MaxAttempts} неверных попыток и помещена в хранилище");
            }

            return AuthResult.Error($"Неверный PIN-код. Осталось попыток: {remaining}");
        }

        _failedAttempts.Remove(cardNumber);
        _session.Begin(card);

        return AuthResult.Ok(new SessionInfo(card.CardNumber, card.HolderName, card.Balance));
    }
}
