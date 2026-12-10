using KostyaBankApp.Domain.Entities;

namespace KostyaBankApp.Domain.Ports.Outbound;

/// <summary>
/// Исходящий порт: формирование и сохранение чеков/справок.
/// </summary>
public interface IReceiptPrinter
{
    string SaveWithdrawDoc(decimal amount, Card card, DateTime transactionDate);

    string SaveBalanceDoc(Card card, DateTime transactionDate);
}
