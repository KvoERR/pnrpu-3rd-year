namespace KostyaBankApp.Domain.Ports.Inbound;

/// <summary>
/// Входящий порт: печать чека по снятию и справки о балансе для текущего сеанса.
/// </summary>
public interface IPrintReceiptUseCase
{
    string PrintWithdrawReceipt(decimal amount);

    string PrintBalanceReceipt();
}
