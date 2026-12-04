namespace KostyaBankApp.Application;

/// <summary>
/// Контракт хранилища наличных.
/// </summary>
public interface IMoneyStorageData
{
    int Sum { get; }
    void Add(int nominal, int count);
    int GetCount(int nominal);
    bool Remove(int nominal, int count);
    void Clear();
    IEnumerable<(int Nominal, int Count)> GetAll();
}
