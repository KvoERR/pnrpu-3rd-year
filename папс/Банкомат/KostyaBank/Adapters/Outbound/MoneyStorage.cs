using System.Collections.Generic;
using System.Linq;
using OfficeOpenXml;

using KostyaBankApp.Domain.Ports.Outbound;
using KostyaBankApp.Domain.Services;


namespace KostyaBankApp.Adapters.Outbound;

/// <summary>
/// Хранилище наличных: состояние в IDictionary (Dictionary можно заменить на SortedDictionary
/// через конструктор) и обмен с Excel. Наружу видны только роли из IMoneyStorage.
/// </summary>
public class MoneyStorage : IMoneyStorage
{
    private readonly IDictionary<int, int> _data;
    private readonly INominalProvider _nominalProvider;
    private readonly string _filePath;

    public MoneyStorage(INominalProvider nominalProvider, string filePath, IDictionary<int, int>? data = null)
    {
        _nominalProvider = nominalProvider ?? throw new ArgumentNullException(nameof(nominalProvider));
        _filePath = filePath ?? throw new ArgumentNullException(nameof(filePath));
        _data = data ?? new Dictionary<int, int>();
        LoadFromExcel();
    }

    public int SumMoney() => _data.Sum(kvp => kvp.Key * kvp.Value);

    public int GetCountByNominal(int nominal) => _data.TryGetValue(nominal, out var count) ? count : 0;

    public void TakeMoney(int amount)
    {
        if (amount > SumMoney())
            throw new InvalidOperationException("Недостаточно средств в хранилище");

        int remaining = amount;
        var billsToTake = new List<(int Nominal, int Count)>();

        foreach (var nominal in _data.Keys.OrderByDescending(x => x))
        {
            if (remaining <= 0) break;

            int available = GetCountByNominal(nominal);
            int canTake = Math.Min(remaining / nominal, available);

            if (canTake > 0)
            {
                billsToTake.Add((nominal, canTake));
                remaining -= nominal * canTake;
            }
        }

        if (remaining > 0)
            throw new InvalidOperationException("Невозможно выдать указанную сумму доступными номиналами");

        foreach (var (nominal, count) in billsToTake)
            RemoveCore(nominal, count);

        SaveToExcel();
    }

    public void AddMoney(int nominal, int count)
    {
        AddCore(nominal, count);
        SaveToExcel();
    }

    public bool RemoveMoney(int nominal, int count)
    {
        if (!RemoveCore(nominal, count))
            return false;

        SaveToExcel();
        return true;
    }

    public int ClearStorage()
    {
        int total = SumMoney();
        _data.Clear();
        SaveToExcel();
        return total;
    }

    public void Reload() => LoadFromExcel();

    private void AddCore(int nominal, int count)
    {
        if (_data.TryGetValue(nominal, out var existing))
            _data[nominal] = existing + count;
        else
            _data[nominal] = count;
    }

    private bool RemoveCore(int nominal, int count)
    {
        if (!_data.TryGetValue(nominal, out var available) || count > available)
            return false;

        _data[nominal] -= count;
        if (_data[nominal] == 0)
            _data.Remove(nominal);

        return true;
    }

    private void LoadFromExcel()
    {
        if (!System.IO.File.Exists(_filePath))
            return;

        ExcelPackage.LicenseContext = LicenseContext.NonCommercial;

        using var package = new ExcelPackage(new System.IO.FileInfo(_filePath));
        var worksheet = package.Workbook.Worksheets[0];

        if (worksheet == null) return;

        _data.Clear();

        int row = 2;
        while (true)
        {
            var nominalStr = ExcelHelper.GetCellString(worksheet, row, 1);
            if (string.IsNullOrEmpty(nominalStr)) break;

            var countStr = ExcelHelper.GetCellString(worksheet, row, 2);

            if (int.TryParse(nominalStr, out var nominal) && int.TryParse(countStr, out var count))
            {
                if (count > 0)
                    AddCore(nominal, count);
            }

            row++;
        }
    }

    private void SaveToExcel()
    {
        ExcelPackage.LicenseContext = LicenseContext.NonCommercial;

        using var package = new ExcelPackage(new System.IO.FileInfo(_filePath));
        var worksheet = package.Workbook.Worksheets[0];

        int maxRows = Math.Max(_data.Count + 1, 7);
        for (int i = 2; i <= maxRows; i++)
        {
            worksheet.ClearCell(i, 1);
            worksheet.ClearCell(i, 2);
        }

        int row = 2;
        foreach (var nominal in _nominalProvider.Nominals)
        {
            worksheet.SetCell(row, 1, nominal);
            worksheet.SetCell(row, 2, GetCountByNominal(nominal));
            row++;
        }

        package.Save();
    }
}
