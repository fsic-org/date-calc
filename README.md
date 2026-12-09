# date-calc — Калькулятор дат

Небольшое десктопное приложение на **C11 + GTK 3** для вычисления разницы между двумя датами и сложения/вычитания лет, месяцев и дней.

## Скриншоты

| Разница между датами | Добавить / вычесть |
| :---: | :---: |
| ![Разница между датами](docs/screenshot-diff.png) | ![Добавить / вычесть](docs/screenshot-add.png) |

## Возможности

- **Разница между датами** — точный календарный расчёт в годах, месяцах, неделях, днях и общем числе дней с учётом високосных лет и концов месяцев.
- **Добавить / вычесть** — прибавление или вычитание лет, месяцев (с корректным приведением конца месяца, например `31 января + 1 месяц → 28/29 февраля`) и дней, включая переходы через 1 год н. э.
- **Удобные действия** — кнопки «Сегодня», «⇄ Поменять» (поменять даты местами), «Сбросить» и «Копировать» (в буфер обмена).
- **Кроссплатформенность** — чистый C11 без локалезависимого `strftime`, одинаковая работа на Linux, macOS и Windows (MSYS2/MinGW-w64).

## Сборка и запуск

### Linux

Установите компилятор, `pkg-config` и заголовочные файлы GTK 3:

```bash
# Debian / Ubuntu
sudo apt install build-essential pkg-config libgtk-3-dev

# Fedora
sudo dnf install gcc make pkgconf-pkg-config gtk3-devel

# ALT Linux
sudo apt-get install gcc make pkg-config libgtk+3-devel
```

Сборка, тесты и установка:

```bash
make
make test
sudo make install PREFIX=/usr
```

### macOS

Установите зависимости через [Homebrew](https://brew.sh/):

```bash
brew install gtk+3 pkg-config
```

Сборка, тесты и запуск:

```bash
make
make test
./date-calc
```

Установка в `/usr/local/bin`:

```bash
make install
```

### Windows (MSYS2 / MinGW-w64)

В терминале **MSYS2 UCRT64**:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-gtk3 make
make
make test
./date-calc.exe
```

`Makefile` автоматически добавляет расширение `.exe` и флаг `-mwindows`, чтобы при запуске приложения не открывалось лишнее консольное окно.

## Тестирование

Модульные тесты проверяют вычисления дат без зависимости от GTK и графического окружения:

```bash
make test
```

## Структура проекта

```text
.
├── date_math.h          # Публичный API календарной математики (чистый C11)
├── date_math.c          # Алгоритмы расчёта дат, склонений и UTF-8 форматирования
├── main.c               # Графический интерфейс на GTK 3
├── tests/
│   └── test_date_math.c # Модульные и property-based тесты календарной логики
├── docs/                # Скриншоты интерфейса
├── Makefile             # Кроссплатформенная сборка, тесты и установка
├── date-calc.desktop    # Ярлык приложения для Linux (Freedesktop)
└── date-calc.spec       # RPM spec-файл (ALT Linux)
```

## Лицензия

Проект распространяется под лицензией **GPL-3.0-or-later** — подробности в файле [LICENSE](LICENSE).
