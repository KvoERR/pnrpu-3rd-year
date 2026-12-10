namespace KostyaBankApp.Application.DTO;

/// <summary>
/// Модель карты для отображения во входном адаптере.
/// </summary>
public sealed record CardDto(
    string CardNumber,
    string MaskedCardNumber,
    string HolderName,
    decimal Balance);
