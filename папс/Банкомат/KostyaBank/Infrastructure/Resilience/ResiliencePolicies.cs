using Polly;
using Polly.CircuitBreaker;
using Polly.Fallback;
using Polly.Retry;
using Polly.Timeout;

using KostyaBankApp.Domain.Exceptions;

namespace KostyaBankApp.Infrastructure.Resilience;

/// <summary>
/// Политики устойчивости для запросов курса.
/// Порядок: Fallback → Circuit Breaker → Retry → Timeout → сам вызов.
/// </summary>
public static class ResiliencePolicies
{
    public static ResiliencePipeline<decimal?> CurrencyRate() =>
        new ResiliencePipelineBuilder<decimal?>()
            .AddFallback(new FallbackStrategyOptions<decimal?>
            {
                ShouldHandle = new PredicateBuilder<decimal?>().Handle<CurrencyRateUnavailableException>(),
                FallbackAction = _ => Outcome.FromResultAsValueTask<decimal?>(null)
            })
            .AddCircuitBreaker(new CircuitBreakerStrategyOptions<decimal?>
            {
                FailureRatio = 1.0,
                MinimumThroughput = 3,
                SamplingDuration = TimeSpan.FromSeconds(20),
                BreakDuration = TimeSpan.FromSeconds(30),
                ShouldHandle = new PredicateBuilder<decimal?>().Handle<CurrencyRateUnavailableException>(e => e.IsTransient)
            })
            .AddRetry(new RetryStrategyOptions<decimal?>
            {
                MaxRetryAttempts = 2,
                Delay = TimeSpan.FromMilliseconds(300),
                BackoffType = DelayBackoffType.Exponential,
                ShouldHandle = new PredicateBuilder<decimal?>().Handle<CurrencyRateUnavailableException>(e => e.IsTransient)
            })
            .AddTimeout(TimeSpan.FromSeconds(5))
            .Build();
}
