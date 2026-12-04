using System.Windows;
using System.Windows.Input;
using KostyaBankApp.Domain;
using KostyaBankApp.Application;

namespace KostyaBankApp.Presentation.ViewModels;

/// <summary>
/// Base class for card operation forms.
/// </summary>
public abstract class CardFormViewModel : BaseViewModel
{
    protected readonly Card Card;
    protected readonly INavigator Navigation;
    private readonly ICommand _backCommand;
    private readonly ICommand _actionCommand;
    private string _messageText = string.Empty;
    private Visibility _messageVisibility = Visibility.Collapsed;
    private bool _printReceipt;

    protected CardFormViewModel(Card card, INavigator navigation)
    {
        Card = card ?? throw new ArgumentNullException(nameof(card));
        Navigation = navigation ?? throw new ArgumentNullException(nameof(navigation));

        _backCommand = new SimpleCommand(() => Navigation.Navigate<MainMenuViewModel>(Card));
        _actionCommand = new SimpleCommand(() =>
        {
            ExecuteAction();
            if (PrintReceipt)
                OnPrintReceipt();
        }, () => CanExecuteAction);
    }

    // Card info
    public string CardNumber => Card.CardNumber;
    public string MaskedCardNumber => $"**** **** **** {CardNumber.Substring(12)}";
    public string HolderName => Card.HolderName;
    public decimal Balance => Card.Balance;

    // Navigation
    public ICommand BackCommand => _backCommand;

    // Action button
    public abstract string ActionButtonText { get; }
    public abstract bool CanExecuteAction { get; }
    public ICommand ActionCommand => _actionCommand;
    protected abstract void ExecuteAction();

    // Message area
    public string MessageText
    {
        get => _messageText;
        protected set => SetProperty(ref _messageText, value);
    }

    public Visibility MessageVisibility
    {
        get => _messageVisibility;
        protected set => SetProperty(ref _messageVisibility, value);
    }

    protected void ShowMessage(string text)
    {
        MessageText = text;
        MessageVisibility = Visibility.Visible;
    }

    protected void ClearMessage()
    {
        MessageText = string.Empty;
        MessageVisibility = Visibility.Collapsed;
    }

    public bool PrintReceipt
    {
        get => _printReceipt;
        set => SetProperty(ref _printReceipt, value);
    }

    /// <summary>
    /// Вызывается при нажатии кнопки действия, если включена печать чека.
    /// Переопределяется в наследниках.
    /// </summary>
    protected virtual void OnPrintReceipt() { }
}
