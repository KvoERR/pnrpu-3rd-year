using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Results;
using KostyaBankApp.Domain.Services;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий сервисного управления хранилищем наличных.
/// </summary>
public class ManageMoneyStorageUseCase : IManageMoneyStorageUseCase
{
    private readonly IMoneyStorage _storage;
    private readonly INominalProvider _nominalProvider;

    public ManageMoneyStorageUseCase(IMoneyStorage storage, INominalProvider nominalProvider)
    {
        _storage = storage ?? throw new ArgumentNullException(nameof(storage));
        _nominalProvider = nominalProvider ?? throw new ArgumentNullException(nameof(nominalProvider));
    }

    public MoneyStorageState GetState()
    {
        var items = _nominalProvider.Nominals
            .OrderByDescending(n => n)
            .Select(n => new NominalCount(n, _storage.GetCountByNominal(n)))
            .ToList();

        return new MoneyStorageState(items, _storage.SumMoney());
    }

    public OperationResult Load(int nominal, int count)
    {
        var validation = Validate(nominal, count);
        if (validation != null)
            return validation;

        _storage.AddMoney(nominal, count);
        return OperationResult.Ok($"Загружено: {count} × {nominal} руб.");
    }

    public OperationResult Unload(int nominal, int count)
    {
        var validation = Validate(nominal, count);
        if (validation != null)
            return validation;

        int available = _storage.GetCountByNominal(nominal);
        int toUnload = Math.Min(count, available);

        if (toUnload == 0)
            return OperationResult.Fail($"Купюр номинала {nominal} нет в хранилище");

        _storage.RemoveMoney(nominal, toUnload);
        return OperationResult.Ok($"Выгружено: {toUnload} × {nominal} руб.");
    }

    public OperationResult Clear()
    {
        int total = _storage.ClearStorage();
        return OperationResult.Ok($"Хранилище очищено. Выгружено {total} руб.");
    }

    public void Reload() => _storage.Reload();

    private OperationResult? Validate(int nominal, int count)
    {
        if (!_nominalProvider.Nominals.Contains(nominal))
            return OperationResult.Fail(
                $"Недопустимый номинал. Доступны: {string.Join(", ", _nominalProvider.Nominals)}");

        if (count <= 0)
            return OperationResult.Fail("Количество должно быть больше нуля");

        return null;
    }
}
