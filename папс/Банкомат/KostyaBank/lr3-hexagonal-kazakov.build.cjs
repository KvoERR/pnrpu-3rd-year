const os = require("os");
const path = require("path");
const fs = require("fs");
const CFG = process.env.XDG_CONFIG_HOME || path.join(os.homedir(), ".config");
const SKILL = path.join(CFG, "gigatool", "skills", "word");
const H = require(path.join(SKILL, "helpers", "index.cjs"));
const docx = require(path.join(SKILL, "vendor", "docx.bundle.cjs"));

(async () => {
  const doc = H.createDoc({
    preset: "gost-2025",
    title: "Отчет по лабораторной работе №3",
    margins: { left: 1701, top: 1134, bottom: 1134, right: 850 },
  });

  // Титульный лист (по образцу отчета ЛР №2)
  doc.paragraph("Министерство науки и высшего образования Российской Федерации", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("Федеральное государственное автономное образовательное учреждение высшего образования", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("ПЕРМСКИЙ НАЦИОНАЛЬНЫЙ ИССЛЕДОВАТЕЛЬСКИЙ ПОЛИТЕХНИЧЕСКИЙ УНИВЕРСИТЕТ (ПНИПУ)", { align: "center", bold: true });
  doc.spacer();
  doc.paragraph("Электротехнический факультет", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("Кафедра «Информационные технологии и автоматизированные системы»", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("Направление подготовки: 09.03.04 «Программная инженерия»", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.spacer(); doc.spacer(); doc.spacer();
  doc.paragraph("ОТЧЕТ О ВЫПОЛНЕНИИ ЛАБОРАТОРНОЙ РАБОТЫ №3", { align: "center", bold: true });
  doc.paragraph("ПО ДИСЦИПЛИНЕ: «ПРОЕКТИРОВАНИЕ АРХИТЕКТУРЫ ПРОГРАММНЫХ СИСТЕМ»", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.spacer();
  doc.paragraph("Тема: «Гексагональная архитектура и интеграция с внешним API»", { align: "center", bold: true });
  doc.spacer(); doc.spacer(); doc.spacer();
  doc.paragraph("Выполнил: студент группы РИС-24-3б Казаков К.В", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("Подпись: _______", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.spacer();
  doc.paragraph("Проверил: доцент каф. ИТАС Викентьева О.Л.", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.paragraph("Подпись: _______", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.spacer();
  doc.paragraph("Дата: ____________________ Оценка: ____________", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.spacer(); doc.spacer(); doc.spacer(); doc.spacer();
  doc.paragraph("г. Пермь, 2026", { align: docx.AlignmentType.CENTER, firstLine: 0 });
  doc.pageBreak();

  // Введение
  doc.heading("ВВЕДЕНИЕ", 1);
  doc.paragraph(
    "Тема работы: переход учебного приложения «KostyaBank» с четырёхслойной архитектуры, полученной в лабораторной работе №2, на гексагональную архитектуру (Ports & Adapters) и интеграция с внешним API курсов валют."
  );
  doc.paragraph(
    "Цель работы: получить практические навыки выделения домена, проектирования входящих и исходящих портов, реализации адаптеров, построения Anti-Corruption Layer и обеспечения устойчивости при обращении к внешнему сервису."
  );
  doc.paragraph(
    "Задачи: проанализировать систему после ЛР №2; выделить домен, не зависящий от инфраструктуры; спроектировать не менее трёх входящих и трёх исходящих портов; реализовать консольный входящий адаптер и исходящие адаптеры; интегрировать внешний API через исходящий порт; построить ACL; добавить Retry, Timeout, Circuit Breaker и Fallback; собрать зависимости в Composition Root."
  );
  doc.paragraph(
    "Инструменты: .NET 8 (C#), консольное приложение, EPPlus для файлового хранилища, Microsoft.Extensions.DependencyInjection, Polly 8.4.2. Исходный код размещён в репозитории (каталог «папс/Банкомат/KostyaBank»)."
  );

  // 1
  doc.heading("1 Анализ системы после ЛР №2", 1);
  doc.paragraph(
    "После ЛР №2 приложение представляло собой WPF-приложение с четырьмя слоями (Domain, Application, Infrastructure, Presentation) и правилом зависимостей внутрь. Сценарии при этом оставались в ViewModel: снятие наличных выполнялось в GetFormViewModel, печать чека — в ShowFormViewModel, а CardAuthService был единственным настоящим use case. Домен был анемичным, а UI знал доменную сущность Card напрямую."
  );
  doc.paragraph(
    "Для перехода к гексагону потребовалось: заменить WPF на консольный входящий адаптер; вынести сценарии из ViewModel в Application; ввести сессию, чтобы адаптер не держал сущность; определить порты в домене; добавить внешний API курсов и ACL."
  );
  doc.table([
    ["Аспект", "После ЛР №2", "После ЛР №3"],
    ["Вход", "WPF, ViewModel, навигатор", "Консольный адаптер, меню"],
    ["Сценарии", "В ViewModel (снятие, печать)", "5 use cases в Application"],
    ["Домен", "Card, анемичная модель", "Card, сервисы, порты, результаты"],
    ["Внешний мир", "Только Excel-файлы", "Excel + API ЦБ РФ"],
    ["Устойчивость", "Нет", "Retry, Timeout, Circuit Breaker, Fallback"],
  ], { widths: [0.18, 0.41, 0.41] });

  // 2
  doc.heading("2 Гексагональная архитектура", 1);
  doc.paragraph(
    "Ядро (Domain и Application) не знает об адаптерах. Взаимодействие идёт только через порты: входящие описывают сценарии, которые вызывает внешний мир, исходящие — потребности ядра во внешних ресурсах. Зависимости направлены строго внутрь: Adapters → Application → Domain."
  );
  doc.heading("2.1 Диаграмма гексагона", 2);
  doc.image(fs.readFileSync("hexagon-diagram.png"), { width: 620, height: 400 });
  doc.paragraph("Рисунок 1 — Гексагон: ядро, порты и адаптеры", { align: docx.AlignmentType.CENTER, firstLine: 0, italic: true });
  doc.paragraph(
    "Слева расположен входящий адаптер Adapters.Inbound.Console, справа — исходящие адаптеры Adapters.Outbound. Порты объявлены в домене и показаны на границе ядра. Пунктирные стрелки — сборка зависимостей в Composition Root (Infrastructure)."
  );

  doc.heading("2.2 Диаграмма компонентов", 2);
  doc.image(fs.readFileSync("component-diagram.png"), { width: 600, height: 192 });
  doc.paragraph("Рисунок 2 — Диаграмма компонентов с направлениями зависимостей", { align: docx.AlignmentType.CENTER, firstLine: 0, italic: true });
  doc.table([
    ["Компонент", "Зависит от", "Через порт"],
    ["Adapters.Inbound.Console", "входящие порты", "да"],
    ["Application (use cases)", "исходящие порты, Domain", "да"],
    ["Adapters.Outbound", "Domain (Card), порты", "реализует"],
    ["Infrastructure", "все адаптеры и use cases", "сборка (DI)"],
  ], { widths: [0.36, 0.42, 0.22] });

  // 3
  doc.heading("3 Порты", 1);
  doc.paragraph(
    "Порт принадлежит домену и описывает доменную потребность, а не технологию. Поэтому в проекте нет типов вида ICbrClient или IExcelRepository: есть ICurrencyProvider и ICardRepository."
  );
  doc.heading("3.1 Входящие порты", 2);
  doc.bullets([
    "IAuthenticateCardUseCase — Authenticate, IsCardBlocked, EndSession; реализация AuthenticateCardUseCase.",
    "IWithdrawCashUseCase — Execute(amount); реализация WithdrawCashUseCase.",
    "IPrintReceiptUseCase — PrintWithdrawReceipt, PrintBalanceReceipt; реализация PrintReceiptUseCase.",
    "IGetBalanceUseCase — GetBalanceAsync; реализация GetBalanceUseCase.",
    "IManageMoneyStorageUseCase — GetState, Load, Unload, Clear, Reload; реализация ManageMoneyStorageUseCase.",
    "IManageCardStorageUseCase — GetCards, Remove, Clear; реализация ManageCardStorageUseCase.",
  ]);

  doc.heading("3.2 Исходящие порты", 2);
  doc.bullets([
    "ICardRepository — поиск карты в базе; реализация ExcelCardRepository.",
    "ICardStorageReader, ICardStorageWriter, ICardStorageRepository — хранилище заблокированных карт; реализация CardStorage.",
    "IMoneyStorageReader, IMoneyStorageWriter, IMoneyStorageReloader — хранилище наличных; реализация MoneyStorage.",
    "IReceiptPrinter — чеки и справки; реализация ExcelPrinter.",
    "ICurrencyProvider — курс валют; реализация CbrCurrencyClient.",
  ]);

  // 4
  doc.heading("4 Адаптеры", 1);
  doc.heading("4.1 Входящий адаптер: консоль", 2);
  doc.paragraph(
    "Adapters.Inbound.Console содержит Program.Main и ConsoleAtm. Адаптер отвечает только за ввод и вывод: читает номер карты и PIN, печатает меню и результаты, преобразует ввод в вызовы use cases. Доменной сущности Card он не видит — после входа получает SessionInfo (номер, держатель, баланс) без PIN-кода, поэтому не может изменить состояние карты в обход сценария."
  );
  doc.paragraph(
    "Сценарии меню: вход по карте; баланс в рублях и долларах; снятие наличных; сервисные операции — хранилище наличных (загрузка, изъятие, очистка, перезагрузка из файла) и хранилище заблокированных карт (просмотр, удаление, очистка)."
  );

  doc.heading("4.2 Исходящие адаптеры", 2);
  doc.table([
    ["Адаптер", "Порт", "Технология"],
    ["CardStorage", "ICardStorageRepository", "EPPlus, xlsx"],
    ["MoneyStorage", "IMoneyStorage", "EPPlus, IDictionary"],
    ["ExcelCardRepository", "ICardRepository", "EPPlus, comp.xlsx"],
    ["ExcelPrinter", "IReceiptPrinter", "текстовые файлы"],
    ["CbrCurrencyClient", "ICurrencyProvider", "HttpClient, XML ЦБ"],
  ], { widths: [0.3, 0.38, 0.32] });
  doc.paragraph(
    "Нотификатор (email) не реализован: в приложении банкомата нет асинхронных уведомлений, а печать чека уже закрыта портом IReceiptPrinter. Введение отдельного IEmailSender дало бы класс без сценария использования, поэтому порт сознательно не добавлен."
  );

  // 5
  doc.heading("5 Anti-Corruption Layer", 1);
  doc.paragraph(
    "Внешний API ЦБ возвращает XML со своим форматом. ACL разделён на три части: DTO ответа (CbrRateDto, CbrDailyDto), маппер CbrRateMapper и клиент CbrCurrencyClient, который переводит HTTP-ошибки в доменное исключение CurrencyRateUnavailableException. Все три типа находятся в Adapters.Outbound и помечены internal."
  );
  doc.table([
    ["Элемент ответа ЦБ", "Поле DTO", "Доменное значение"],
    ["Valute/CharCode", "CharCode", "код валюты (ключ таблицы)"],
    ["Valute/Nominal", "Nominal", "номинал для пересчёта"],
    ["Valute/Value", "Value", "рублей за номинал"],
    ["Пересчёт", "—", "rate = руб/ед.(from) / руб/ед.(to)"],
  ], { widths: [0.34, 0.28, 0.38] });
  doc.paragraph(
    "В домен попадает только decimal (курс) и доменное исключение. Правило «домен не импортирует DTO внешнего API» проверено поиском по каталогу Domain: упоминаний Cbr, Polly, System.Net.Http и Adapters нет."
  );

  // 6
  doc.heading("6 Sequence-диаграмма ключевого сценария", 1);
  doc.image(fs.readFileSync("sequence-balance.png"), { width: 600, height: 391 });
  doc.paragraph("Рисунок 3 — Просмотр баланса в долларах", { align: docx.AlignmentType.CENTER, firstLine: 0, italic: true });
  doc.paragraph(
    "Сценарий: консоль вызывает IGetBalanceUseCase; use case берёт карту из сессии и запрашивает курс через ICurrencyProvider; декоратор ResilientCurrencyProvider прогоняет вызов через политики; CbrCurrencyClient выполняет HTTP-запрос и маппит ответ. При ошибке Fallback возвращает null, и use case отдаёт BalanceInfo только с рублями."
  );

  // 7
  doc.heading("7 Интеграция с внешним API", 1);
  doc.heading("7.1 Выбор API и обоснование", 2);
  doc.paragraph(
    "Для отображения баланса в долларах нужен курс RUB → USD. Изначально рассматривался Frankfurter (api.frankfurter.app) из методических указаний, однако он публикует справочные курсы ЕЦБ, в которых рубль отсутствует: запрос latest?from=RUB&to=USD возвращает 404, а в списке валют рубля нет. Поэтому источником выбран ЦБ РФ (cbr.ru/scripts/XML_daily.asp): он отдаёт официальный курс рубля к доллару без ключа и стабильно доступен. Порт ICurrencyProvider оставляет возможность заменить адаптер одной регистрацией в Composition Root."
  );
  doc.heading("7.2 Контракт", 2);
  doc.paragraph(
    "Ответ — XML с корнем ValCurs и элементами Valute. Для каждой валюты используются CharCode, Nominal и Value; курс рубля за единицу валюты равен Value / Nominal. Файл приходит в windows-1251, поэтому адаптер читает байты как Latin1: коды валют и числа — ASCII, кириллица не нужна."
  );
  doc.heading("7.3 Обработка ошибок", 2);
  doc.table([
    ["Ситуация", "Исключение", "Повтор", "Поведение"],
    ["4xx (кроме 429)", "ClientError", "нет", "fallback: только рубли"],
    ["5xx, 429", "Unavailable", "да", "fallback после повторов"],
    ["Timeout / сеть", "Unavailable", "да", "fallback после повторов"],
    ["Битый XML, нет валюты", "InvalidResponse", "нет", "fallback: только рубли"],
  ], { widths: [0.26, 0.28, 0.14, 0.32] });
  doc.heading("7.4 Политики устойчивости", 2);
  doc.table([
    ["Политика", "Параметры", "Эффект"],
    ["Fallback", "значение null", "деградация до рублёвого баланса"],
    ["Circuit Breaker", "3 отказа, пауза 30 с", "не долбит упавший сервис"],
    ["Retry", "2 повтора, backoff от 300 мс", "переживает временные сбои"],
    ["Timeout", "5 с на попытку", "не зависает на медленном API"],
  ], { widths: [0.24, 0.4, 0.36] });
  doc.paragraph(
    "Проверка: при штатной работе баланс 1 052 ₽ отображается как $12.71 при курсе 82,7717 ₽/$; при подмене URL на несуществующий ресурс (404) приложение выводит «Курс доллара недоступен» и не завершается с ошибкой."
  );

  // 8
  doc.heading("8 Защита домена от изменений внешнего API", 1);
  doc.paragraph("Стратегия обработки breaking changes:");
  doc.bullets([
    "изоляция: разбор ответа и DTO находятся только в Adapters.Outbound.Cbr, домен и Application о них не знают;",
    "валидация контракта: обязательные узлы CharCode, Nominal, Value; пустой список валют — InvalidResponse;",
    "версионирование: URL и формат зафиксированы в одном классе, при смене версии добавляется новый DTO и маппер;",
    "контрактные тесты: сохранять реальные ответы (успех, 404, битый XML, отсутствие USD) как фикстуры;",
    "деградация вместо отказа: несовместимый ответ даёт fallback на рубли, а Circuit Breaker снижает нагрузку;",
    "порядок миграции: новый DTO → поддержка двух версий в маппере → тесты на фикстурах → переключение в Composition Root → удаление старого;",
    "запрет на протечку: типы из Adapters не появляются в Domain и Application, проверка выполняется поиском по каталогам."
  ]);

  // 9
  doc.heading("9 Выводы", 1);
  doc.paragraph(
    "В ходе работы приложение переведено на гексагональную архитектуру: ядро (Domain и Application) не зависит от инфраструктуры, взаимодействие идёт через входящие и исходящие порты, а консольный адаптер заменил WPF без изменения сценариев."
  );
  doc.paragraph(
    "Интеграция с внешним API выполнена через порт ICurrencyProvider и адаптер CbrCurrencyClient. Anti-Corruption Layer не пропускает DTO внешнего API в домен: наружу выходят только число курса и доменное исключение. Устойчивость обеспечена политиками Fallback, Circuit Breaker, Retry и Timeout; при недоступности API приложение сохраняет работоспособность и показывает рублёвый баланс."
  );
  doc.paragraph(
    "Гексагон проверяется не наличием REST, а возможностью добавить новый входной адаптер без изменения домена: для этого достаточно реализовать вызовы существующих use cases и зарегистрировать адаптер в Composition Root."
  );

  // Источники
  doc.heading("Список использованных источников", 1);
  doc.bullets([
    "Кокбёрн А. Hexagonal Architecture (Ports and Adapters). — 2005.",
    "Мартин Р. Чистая архитектура. Искусство разработки программного обеспечения. — СПб.: Питер, 2018.",
    "Фаулер М. Архитектура корпоративных программных приложений. — М.: Вильямс, 2006.",
    "Гамма Э., Хелм Р., Джонсон Р., Влиссидес Дж. Приёмы объектно-ориентированного проектирования. — СПб.: Питер, 2018.",
    "Seemann M., van Deursen S. Dependency Injection: Principles, Practices, and Patterns. — Manning, 2019.",
    "Polly documentation — github.com/App-vNext/Polly.",
    "Банк России. Официальные курсы валют — cbr.ru/scripts/XML_daily.asp."
  ]);

  await doc.save("lr3-hexagonal-kazakov.docx");
  console.log("wrote lr3-hexagonal-kazakov.docx");
})();
