using System.Globalization;

using KostyaBankApp.Application.Mappers;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Adapters.Inbound.ConsoleUi;

/// <summary>
/// Консольный входной адаптер: меню банкомата и преобразование ввода в вызовы use cases.
/// Namespace называется ConsoleUi, а не Console, чтобы не перекрывать System.Console.
/// Доменной сущности Card адаптер не видит — только снимок сессии.
/// </summary>
public sealed class ConsoleAtm
{
    private static readonly CultureInfo UsdCulture = CultureInfo.GetCultureInfo("en-US");

    private readonly IAuthenticateCardUseCase _auth;
    private readonly IWithdrawCashUseCase _withdraw;
    private readonly IPrintReceiptUseCase _print;
    private readonly IGetBalanceUseCase _balance;
    private readonly IManageMoneyStorageUseCase _moneyStorage;
    private readonly IManageCardStorageUseCase _cardStorage;
    private readonly CardMapper _mapper;

    private SessionInfo? _session;

    public ConsoleAtm(
        IAuthenticateCardUseCase auth,
        IWithdrawCashUseCase withdraw,
        IPrintReceiptUseCase print,
        IGetBalanceUseCase balance,
        IManageMoneyStorageUseCase moneyStorage,
        IManageCardStorageUseCase cardStorage,
        CardMapper mapper)
    {
        _auth = auth ?? throw new ArgumentNullException(nameof(auth));
        _withdraw = withdraw ?? throw new ArgumentNullException(nameof(withdraw));
        _print = print ?? throw new ArgumentNullException(nameof(print));
        _balance = balance ?? throw new ArgumentNullException(nameof(balance));
        _moneyStorage = moneyStorage ?? throw new ArgumentNullException(nameof(moneyStorage));
        _cardStorage = cardStorage ?? throw new ArgumentNullException(nameof(cardStorage));
        _mapper = mapper ?? throw new ArgumentNullException(nameof(mapper));
    }

    public async Task RunAsync()
    {
        while (true)
        {
            Header("KostyaBank — банкомат");
            System.Console.WriteLine("Вставьте карту. Пустая строка — завершить работу.");
            var cardNumber = Ask("Номер карты: ");
            if (string.IsNullOrWhiteSpace(cardNumber))
                return;

            if (_auth.IsCardBlocked(cardNumber))
            {
                Error("Карта заблокирована и помещена в хранилище.");
                Pause();
                continue;
            }

            var pin = Ask("PIN-код: ");
            var result = _auth.Authenticate(cardNumber, pin);

            if (!result.Success || result.Session == null)
            {
                Error(result.ErrorMessage ?? "Не удалось войти");
                Pause();
                continue;
            }

            _session = result.Session;
            await CardSessionMenuAsync();
        }
    }

    private async Task CardSessionMenuAsync()
    {
        while (true)
        {
            Header("Главное меню");
            PrintSession();
            System.Console.WriteLine("1) Баланс");
            System.Console.WriteLine("2) Снять наличные");
            System.Console.WriteLine("3) Сервисные операции");
            System.Console.WriteLine("4) Завершить сеанс");

            switch (Ask("Выберите пункт: "))
            {
                case "1": await ShowBalanceAsync(); break;
                case "2": Withdraw(); break;
                case "3": ServiceMenu(); break;
                case "4":
                    _auth.EndSession();
                    _session = null;
                    return;
                default: Error("Нет такого пункта"); Pause(); break;
            }
        }
    }

    private async Task ShowBalanceAsync()
    {
        Header("Баланс");
        PrintSession();

        var balance = await _balance.GetBalanceAsync();

        System.Console.WriteLine($"Баланс: {balance.Rub:C0}");

        if (balance.Usd is decimal usd && balance.UsdRate is decimal rate)
            System.Console.WriteLine($"В долларах: {usd.ToString("C2", UsdCulture)} (курс ЦБ: {1m / rate:0.0000} ₽/$)");
        else
            System.Console.WriteLine("Курс доллара недоступен: показан только рублёвый баланс.");

        if (YesNo("Печать справки? (д/н): "))
        {
            var path = _print.PrintBalanceReceipt();
            Ok($"Справка сохранена: {path}");
        }

        Pause();
    }

    private void Withdraw()
    {
        Header("Снятие наличных");
        PrintSession();

        var amount = AskDecimal("Сумма: ");
        var result = _withdraw.Execute(amount);

        if (!result.Success)
        {
            Error(result.Message);
            Pause();
            return;
        }

        _session = _session! with { Balance = result.Balance };
        Ok(result.Message);

        if (YesNo("Печать чека? (д/н): "))
        {
            var path = _print.PrintWithdrawReceipt(amount);
            Ok($"Чек сохранён: {path}");
        }

        Pause();
    }

    private void ServiceMenu()
    {
        while (true)
        {
            Header("Сервисные операции");
            System.Console.WriteLine("1) Хранилище наличных");
            System.Console.WriteLine("2) Хранилище карт");
            System.Console.WriteLine("3) Назад");

            switch (Ask("Выберите пункт: "))
            {
                case "1": MoneyStorageMenu(); break;
                case "2": CardStorageMenu(); break;
                case "3": return;
                default: Error("Нет такого пункта"); Pause(); break;
            }
        }
    }

    private void MoneyStorageMenu()
    {
        while (true)
        {
            Header("Хранилище наличных");
            var state = _moneyStorage.GetState();

            foreach (var item in state.Items)
                System.Console.WriteLine($"{item.Nominal,6} руб. × {item.Count}");

            System.Console.WriteLine($"Итого: {state.Total} руб.");
            System.Console.WriteLine();
            System.Console.WriteLine("1) Загрузить купюры");
            System.Console.WriteLine("2) Изъять купюры");
            System.Console.WriteLine("3) Очистить хранилище");
            System.Console.WriteLine("4) Перезагрузить из файла");
            System.Console.WriteLine("5) Назад");

            switch (Ask("Выберите пункт: "))
            {
                case "1":
                    ShowResult(_moneyStorage.Load(AskInt("Номинал: "), AskInt("Количество: ")));
                    break;
                case "2":
                    ShowResult(_moneyStorage.Unload(AskInt("Номинал: "), AskInt("Количество: ")));
                    break;
                case "3":
                    ShowResult(_moneyStorage.Clear());
                    break;
                case "4":
                    _moneyStorage.Reload();
                    Ok("Данные перезагружены из файла");
                    break;
                case "5":
                    return;
                default:
                    Error("Нет такого пункта");
                    break;
            }

            Pause();
        }
    }

    private void CardStorageMenu()
    {
        while (true)
        {
            Header("Хранилище заблокированных карт");
            var cards = _cardStorage.GetCards();

            if (cards.Count == 0)
                System.Console.WriteLine("Хранилище пусто.");
            else
                foreach (var card in cards)
                {
                    var masked = card.CardNumber.Length >= 4
                        ? $"**** **** **** {card.CardNumber[^4..]}"
                        : card.CardNumber;
                    System.Console.WriteLine($"{masked}  {card.HolderName}  {card.Balance:C0}");
                }

            System.Console.WriteLine();
            System.Console.WriteLine("1) Удалить карту по номеру");
            System.Console.WriteLine("2) Очистить хранилище");
            System.Console.WriteLine("3) Назад");

            switch (Ask("Выберите пункт: "))
            {
                case "1":
                    var number = Ask("Номер карты: ");
                    Ok(_cardStorage.Remove(number) ? "Карта удалена из хранилища" : "Карта не найдена");
                    break;
                case "2":
                    _cardStorage.Clear();
                    Ok("Хранилище карт очищено");
                    break;
                case "3":
                    return;
                default:
                    Error("Нет такого пункта");
                    break;
            }

            Pause();
        }
    }

    private void PrintSession()
    {
        var dto = _mapper.ToDto(_session!);
        System.Console.WriteLine($"Карта: {dto.MaskedCardNumber}  ({dto.HolderName})");
        System.Console.WriteLine();
    }

    private static void ShowResult(OperationResult result)
    {
        if (result.Success)
            Ok(result.Message);
        else
            Error(result.Message);
    }

    private static string Ask(string prompt)
    {
        System.Console.Write(prompt);
        return (System.Console.ReadLine() ?? string.Empty).Trim();
    }

    private static int AskInt(string prompt)
    {
        while (true)
        {
            System.Console.Write(prompt);
            var raw = (System.Console.ReadLine() ?? string.Empty).Trim();
            if (int.TryParse(raw, out var value))
                return value;

            Error("Введите целое число");
        }
    }

    private static decimal AskDecimal(string prompt)
    {
        while (true)
        {
            System.Console.Write(prompt);
            var raw = (System.Console.ReadLine() ?? string.Empty).Trim();
            if (decimal.TryParse(raw, out var value))
                return value;

            Error("Введите число");
        }
    }

    private static bool YesNo(string prompt)
    {
        System.Console.Write(prompt);
        var raw = (System.Console.ReadLine() ?? string.Empty).Trim().ToLowerInvariant();
        return raw is "д" or "да" or "y" or "yes";
    }

    private static void Pause()
    {
        System.Console.WriteLine();
        System.Console.Write("Нажмите Enter...");
        System.Console.ReadLine();
    }

    private static void Header(string title)
    {
        System.Console.WriteLine();
        System.Console.WriteLine(new string('=', 48));
        System.Console.WriteLine("  " + title);
        System.Console.WriteLine(new string('=', 48));
    }

    private static void Ok(string message) => System.Console.WriteLine("  " + message);

    private static void Error(string message) => System.Console.WriteLine("! " + message);
}
