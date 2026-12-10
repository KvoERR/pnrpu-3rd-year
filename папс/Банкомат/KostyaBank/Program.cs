using System.Text;
using Microsoft.Extensions.DependencyInjection;

using KostyaBankApp.Adapters.Inbound.ConsoleUi;
using KostyaBankApp.Infrastructure;

namespace KostyaBankApp;

public static class Program
{
    public static async Task Main()
    {
        Console.OutputEncoding = Encoding.UTF8;
        Console.InputEncoding = Encoding.UTF8;

        using var provider = CompositionRoot.Build(AppContext.BaseDirectory);
        await provider.GetRequiredService<ConsoleAtm>().RunAsync();
    }
}
