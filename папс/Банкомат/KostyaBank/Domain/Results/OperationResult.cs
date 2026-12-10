namespace KostyaBankApp.Domain.Results;

/// <summary>
/// Результат операции use case: успех/отказ и причина.
/// </summary>
public sealed record OperationResult(bool Success, string Message)
{
    public static OperationResult Ok(string message) => new(true, message);
    public static OperationResult Fail(string message) => new(false, message);
}
