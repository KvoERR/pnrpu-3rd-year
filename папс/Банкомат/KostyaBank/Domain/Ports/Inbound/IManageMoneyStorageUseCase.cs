using KostyaBankApp.Domain.Results;

namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: сервисное управление хранилищем наличных.
/// </summary>
public interface IManageMoneyStorageUseCase
{
    MoneyStorageState GetState();

    OperationResult Load(int nominal, int count);

    OperationResult Unload(int nominal, int count);

    OperationResult Clear();

    void Reload();
}
