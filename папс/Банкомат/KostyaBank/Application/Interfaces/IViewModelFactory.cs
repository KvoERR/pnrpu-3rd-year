namespace KostyaBankApp.Application;

/// <summary>
/// Factory для создания ViewModel через DI.
/// Заменяет Service Locator (IServiceProvider) паттерн.
/// </summary>
public interface IViewModelFactory
{
    T Create<T>(params object[] args) where T : class;
}
