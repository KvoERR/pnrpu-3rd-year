using Polly;

using KostyaBankApp.Domain.Ports.Outbound;

namespace KostyaBankApp.Infrastructure.Resilience;

/// <summary>
/// Декоратор порта ICardProvider: пропускает вызов через политики
/// (fallback, circuit breaker, retry, timeout), не меняя контракт порта.
/// </summary>
public sealed class ResilientCurrencyProvider : ICurrencyProvider
{
    private readonly ICurrencyProvider _inner;
    private readonly ResiliencePipeline<decimal?> _pipeline;

    public ResilientCurrencyProvider(ICurrencyProvider inner, ResiliencePipeline<decimal?> pipeline)
    {
        _inner = inner ?? throw new ArgumentNullException(nameof(inner));
        _pipeline = pipeline ?? throw new ArgumentNullException(nameof(pipeline));
    }

    public Task<decimal?> GetRateAsync(string from, string to, CancellationToken cancellationToken = default)
        => _pipeline.ExecuteAsync(
            async token => await _inner.GetRateAsync(from, to, token),
            cancellationToken).AsTask();
}
