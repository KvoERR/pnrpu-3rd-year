using Microsoft.Extensions.DependencyInjection;

using KostyaBankApp.Adapters.Inbound.ConsoleUi;
using KostyaBankApp.Adapters.Outbound;
using KostyaBankApp.Application.Mappers;
using KostyaBankApp.Application.Session;
using KostyaBankApp.Application.UseCases;
using KostyaBankApp.Infrastructure.Resilience;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Services;

namespace KostyaBankApp.Infrastructure;

/// <summary>
/// Composition Root: единственное место, где собираются адаптеры и ядро.
/// </summary>
public static class CompositionRoot
{
    public static ServiceProvider Build(string baseDir)
    {
        var services = new ServiceCollection();

        var nominalProvider = new DefaultNominalProvider();
        var cardStorage = new CardStorage(Path.Combine(baseDir, "card_storage.xlsx"));
        var moneyStorage = new MoneyStorage(nominalProvider, Path.Combine(baseDir, "money_storage.xlsx"));

        // исходящие порты
        services.AddSingleton<ICardRepository>(new ExcelCardRepository(Path.Combine(baseDir, "comp.xlsx")));
        services.AddSingleton<ICardStorageRepository>(cardStorage);
        services.AddSingleton<ICardStorageReader>(cardStorage);
        services.AddSingleton<ICardStorageWriter>(cardStorage);
        services.AddSingleton<IMoneyStorage>(moneyStorage);
        services.AddSingleton<IMoneyStorageReader>(moneyStorage);
        services.AddSingleton<IMoneyStorageWriter>(moneyStorage);
        services.AddSingleton<IMoneyStorageReloader>(moneyStorage);
        services.AddSingleton<IReceiptPrinter>(new ExcelPrinter(Path.Combine(baseDir, "Output")));
        services.AddSingleton(new HttpClient { Timeout = TimeSpan.FromSeconds(10) });
        services.AddSingleton<ICurrencyProvider>(sp => new ResilientCurrencyProvider(
            new CbrCurrencyClient(sp.GetRequiredService<HttpClient>()),
            ResiliencePolicies.CurrencyRate()));
        services.AddSingleton<INominalProvider>(nominalProvider);
        services.AddSingleton<ICardValidator, CardValidator>();

        // сеанс и входящие порты
        services.AddSingleton<ICardSession, CardSession>();
        services.AddSingleton<IAuthenticateCardUseCase, AuthenticateCardUseCase>();
        services.AddSingleton<IWithdrawCashUseCase, WithdrawCashUseCase>();
        services.AddSingleton<IPrintReceiptUseCase, PrintReceiptUseCase>();
        services.AddSingleton<IGetBalanceUseCase, GetBalanceUseCase>();
        services.AddSingleton<IManageMoneyStorageUseCase, ManageMoneyStorageUseCase>();
        services.AddSingleton<IManageCardStorageUseCase, ManageCardStorageUseCase>();

        services.AddSingleton<CardMapper>();
        services.AddSingleton<ConsoleAtm>();

        return services.BuildServiceProvider();
    }
}
