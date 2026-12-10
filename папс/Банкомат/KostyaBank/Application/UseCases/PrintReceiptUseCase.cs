using KostyaBankApp.Application.Session;
using KostyaBankApp.Domain.Ports.Inbound;
using KostyaBankApp.Domain.Ports.Outbound;

namespace KostyaBankApp.Application.UseCases;

/// <summary>
/// Сценарий печати: чек по снятию и справка о балансе для карты текущего сеанса.
/// </summary>
public class PrintReceiptUseCase : IPrintReceiptUseCase
{
    private readonly IReceiptPrinter _printer;
    private readonly ICardSession _session;

    public PrintReceiptUseCase(IReceiptPrinter printer, ICardSession session)
    {
        _printer = printer ?? throw new ArgumentNullException(nameof(printer));
        _session = session ?? throw new ArgumentNullException(nameof(session));
    }

    public string PrintWithdrawReceipt(decimal amount)
        => _printer.SaveWithdrawDoc(amount, RequireCard(), DateTime.Now);

    public string PrintBalanceReceipt()
        => _printer.SaveBalanceDoc(RequireCard(), DateTime.Now);

    private Domain.Entities.Card RequireCard()
        => _session.Current ?? throw new InvalidOperationException("Сеанс не начат: вставьте карту");
}
