using System.Collections.ObjectModel;

namespace KostyaBankApp.Application;

/// <summary>
/// Поставщик доступных номиналов купюр.
/// Открывает для расширения: новый номинал = добавить новый класс-провайдер.
/// </summary>
public interface INominalProvider
{
    ReadOnlyCollection<int> Nominals { get; }
}
