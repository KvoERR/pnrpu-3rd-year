namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Результат выдачи наличных: успех, сообщение и баланс после операции.
/// </summary>
public sealed record WithdrawResult(bool Success, string Message, decimal Balance);
