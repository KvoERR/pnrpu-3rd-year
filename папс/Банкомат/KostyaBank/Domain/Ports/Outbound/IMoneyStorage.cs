namespace KostyaBankApp.Domain.Ports.Outbound;

/// <summary>
/// Чтение состояния хранилища наличных.
/// </summary>
public interface IMoneyStorageReader
{
    int SumMoney();
    int GetCountByNominal(int nominal);
}

/// <summary>
/// Изменение хранилища наличных.
/// </summary>
public interface IMoneyStorageWriter
{
    void TakeMoney(int amount);
    void AddMoney(int nominal, int count);
    bool RemoveMoney(int nominal, int count);
    int ClearStorage();
}

/// <summary>
/// Перезагрузка данных хранилища из внешнего источника.
/// </summary>
public interface IMoneyStorageReloader
{
    void Reload();
}

/// <summary>
/// Объединённый порт хранилища наличных.
/// </summary>
public interface IMoneyStorage : IMoneyStorageReader, IMoneyStorageWriter, IMoneyStorageReloader { }
