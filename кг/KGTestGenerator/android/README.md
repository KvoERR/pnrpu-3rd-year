# Генератор тестов — Android (Kotlin)

Порт десктопной версии на Python/Flet: список тестов → варианты → лента PNG
для печати (57 мм, 300 dpi, поворот на 90°).

## Что нужно

- Android Studio (Ladybug или новее) — вместе с ней придут JDK 17 и Android SDK 35;
- либо JDK 17 + Android SDK 35 и `ANDROID_HOME` для сборки из консоли.

## Запуск

1. Android Studio → **Open** → папка `android` (не `KGTestGenerator`).
2. Дождаться Gradle Sync (скачает зависимости).
3. Выбрать эмулятор или телефон, нажать **Run**.

Сборка из консоли:

```powershell
.\gradlew.bat assembleDebug
# APK: app\build\outputs\apk\debug\app-debug.apk
```

Установка на подключённый телефон:

```powershell
adb install -r app\build\outputs\apk\debug\app-debug.apk
```

## Структура

```
app/src/main/java/ru/pnrpu/kgtest/
  MainActivity.kt            — точка входа, Compose
  data/Models.kt             — Test, Variant, TestsData (как в tests.json)
  data/TestsRepository.kt    — чтение/запись JSON
  data/TestsViewModel.kt     — состояние, галерея, генерация PNG
  render/TapeRenderer.kt     — рендер ленты (порт test_renderer.py)
  ui/KgTestApp.kt            — экраны: список тестов и варианты
app/src/main/res/font/       — DejaVu Sans (свободная лицензия)
app/src/main/assets/         — лицензия шрифта
```

## Соответствие Python-версии

| Python | Kotlin |
|---|---|
| `data/tests.json` | `filesDir/tests.json` (тот же формат) |
| `output/*.png` | `filesDir/output/*.png` |
| `appfont/DejaVuSans*.ttf` | `res/font/dejavu_sans*.ttf` |
| `os.startfile(OUT_DIR)` | кнопка «Поделиться» (`ACTION_SEND` + FileProvider) |
| `FilePicker.pick_files` | `ActivityResultContracts.PickVisualMedia` |
| Pillow `Image`/`ImageDraw` | `Bitmap`/`Canvas`/`Paint` |
| поворот `ROTATE_270` | `Matrix().postRotate(90f)` |

Константы рендера совпадают: 57 мм × 300 dpi = 673 px, колонка 60 мм,
шрифты 50/44 px, поля 16/18 px.

## Перенос данных с компьютера

Формат `tests.json` одинаковый. На отладочной сборке файл можно положить так:

```powershell
adb push ..\data\tests.json /data/local/tmp/tests.json
adb shell run-as ru.pnrpu.kgtest cp /data/local/tmp/tests.json files/tests.json
```

Пути к картинкам в старом файле указывают на Windows-диск — на телефоне их
нужно выбрать заново кнопкой «Картинка».

## Отличия от десктопной версии

- Файлы лежат в приватном хранилище приложения; готовый PNG отдаётся через
  «Поделиться» (печать, мессенджер, сохранение в галерею).
- Шрифт всегда DejaVu из ресурсов, системные шрифты Windows не используются.
