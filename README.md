# Budgy – Your Budget Buddy

Budgy is a personal budgeting app for phones first, with a desktop layout too.
It is our CIS 25 C++ major project: the budgeting rules are plain C++ classes,
and the screens are built with Qt 6 Quick (QML).

Budgy is a **local prototype**. Everything stays on your device: there are
no bank connections, no accounts, no cloud sync, and no payments.

| Phone: dashboard | Phone: budgets | Budget alert |
|---|---|---|
| ![Dashboard](docs/screenshots/dashboard.png) | ![Budgets](docs/screenshots/budgets.png) | ![Alert](docs/screenshots/budget-alert.png) |

| Add transaction | Transactions | Settings |
|---|---|---|
| ![Add](docs/screenshots/add-transaction.png) | ![Transactions](docs/screenshots/transactions.png) | ![Settings](docs/screenshots/settings.png) |

Desktop window (side navigation rail, two-column dashboard):

![Desktop](docs/screenshots/desktop.png)

## Features

- **First launch** asks for your starting balance.
- **Add income or expenses** with amount, description, category, and date
  (`YYYY-MM-DD`). Bad input is rejected with a clear message.
- **Current balance** is always *calculated* from the starting balance and the
  transactions. It is never saved separately, so it cannot get out of sync.
- **Transactions screen** lists everything newest first, grouped by month,
  with All / Income / Expenses filters and delete (with confirmation).
- **Monthly budgets per category.** A limit repeats every month. Each category
  has exactly one budget; editing it updates the limit instead of adding a copy.
- **Budget progress** shows spent, remaining, a progress bar, and a status:
  *On track*, *Near limit* (80%+), *Limit reached*, or *Over budget*. Each
  status has an icon and words, not just a colour.
- **Instant alerts.** Recording an expense that reaches or passes a category
  limit pops up a warning right away. The Budgets tab shows a red badge.
- **Browse months** on the Budgets screen to see earlier or later months.
- **Saves automatically** after every change and restores on relaunch.
  Loaded data is validated. If the file is damaged, Budgy says why, keeps a
  copy (`budgy_data.txt.damaged`), and starts fresh instead of crashing.
- **Settings**: change the starting balance, see where data is stored, and
  reset all data (with a clear confirmation).

## Project layout

```
CMakeLists.txt            Build script for all targets
src/core/                 CIS 25 classes (standard C++ only, no Qt)
    Transaction.*           one income or expense
    Budget.*                one category's monthly limit
    BudgetManager.*         list of transactions and budgets, all calculations
    AlertSystem.*           decides budget status and warning messages
    FileStorage.*           saves/loads the data file
    Validation.*            date and money checks (new)
src/console/main.cpp      The original menu-driven console program
src/app/                  Qt app (new)
    main.cpp                Qt entry point
    BudgyController.*       bridge between QML and the core classes
qml/                      Screens (new)
    Main.qml                window, navigation, pop-ups
    SetupPage.qml, DashboardPage.qml, TransactionsPage.qml,
    AddTransactionPage.qml, BudgetsPage.qml, SettingsPage.qml
    Theme.qml               shared colours and sizes
    components/             reusable pieces (cards, buttons, icons, ...)
tests/core_tests.cpp      Checks for the core classes
docs/screenshots/         Screenshots used in this README
```

The project builds **three separate programs**, each with its own `main()`:

| Target | What it is | Needs Qt? |
|---|---|---|
| `budgy_console` | The original text menu app | No |
| `budgy_app` | The graphical phone/desktop app | Yes (Qt 6.4+) |
| `budgy_core_tests` | Automatic checks of the rules | No |

## Class diagram

```mermaid
classDiagram
    class Transaction {
        -TransactionType type
        -long long amountCents
        -string description
        -string category
        -string date
        +isValid() bool
    }
    class Budget {
        -string category
        -long long monthlyLimitCents
        +hasReachedLimit(spent) bool
        +getRemainingCents(spent) long long
        +setMonthlyLimitCents(limit)
    }
    class BudgetManager {
        -vector~Transaction~ transactions
        -vector~Budget~ budgets
        -long long startingBalanceCents
        +addTransaction(t) bool
        +addBudget(b) bool
        +calculateCurrentBalance() long long
        +calculateCategorySpendingCents(category, month) long long
        +calculateMonthlyIncomeCents(month) long long
        +calculateMonthlyExpenseCents(month) long long
    }
    class AlertSystem {
        +checkBudget(budget, spent) string
        +getStatus(budget, spent) BudgetStatus
    }
    class FileStorage {
        +saveToFile(name, manager) bool
        +loadFromFile(name, manager) bool
        +getLastError() string
    }
    class BudgyController {
        <<QObject>>
        +balanceText
        +transactions
        +budgets
        +addTransaction()
        +setBudget()
    }

    BudgetManager "1" *-- "0..*" Transaction : manages
    BudgetManager "1" *-- "0..*" Budget : tracks
    AlertSystem ..> Budget : checks spending limits
    FileStorage ..> BudgetManager : saves and loads
    BudgyController *-- BudgetManager
    BudgyController *-- AlertSystem
    BudgyController *-- FileStorage
```

## Building and running

You need a C++17 compiler and CMake 3.16+. For the graphical app you also
need **Qt 6.4 or newer** with the *Qt Quick* and *Qt Quick Controls* modules.

### Ubuntu / Debian

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev \
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
    qml6-module-qtquick-window qml6-module-qtquick-templates \
    qml6-module-qtquick-shapes qml6-module-qtqml-workerscript

cmake -S . -B build
cmake --build build -j
./build/budgy_app          # graphical app
./build/budgy_console      # console app
ctest --test-dir build     # run the core tests
```

### Windows or macOS

1. Install Qt 6 with the **Qt Online Installer** (pick a desktop kit such as
   *MSVC 2022 64-bit*, *MinGW*, or *macOS*).
2. Open `CMakeLists.txt` in **Qt Creator** and press Run. Pick `budgy_app` or
   `budgy_console` as the run target.

Or from a terminal, pointing CMake at your Qt folder:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/msvc2022_64   # or ~/Qt/6.8.0/macos
cmake --build build --config Release
```

### Console only (no Qt installed)

```bash
cmake -S . -B build -DBUDGY_BUILD_GUI=OFF
cmake --build build
./build/budgy_console
```

If Qt is missing, CMake prints a warning and still builds the console program.

### Android

Android builds need extra tools: **Qt for Android** (installed with the Qt
Online Installer), the **Android SDK**, the **Android NDK** (the version your Qt
release asks for), and a **JDK 17**. The easiest way:

1. In Qt Creator, open *Preferences → Devices → Android* and let it download
   the SDK/NDK.
2. Open the project, choose an *Android Qt 6* kit, connect a phone with USB
   debugging (or start an emulator), and press Run.

From a terminal, use the `qt-cmake` script that comes with the Android kit:

```bash
~/Qt/6.8.0/android_arm64_v8a/bin/qt-cmake -S . -B build-android \
    -DANDROID_SDK_ROOT=$HOME/Android/Sdk -DANDROID_NDK_ROOT=$HOME/Android/Sdk/ndk/<version>
cmake --build build-android --target apk
```

The package name and version are already set in `CMakeLists.txt`.

### iOS

iOS builds require a **Mac with Xcode** and the **Qt for iOS** kit. Choose the
iOS kit in Qt Creator, or run `~/Qt/6.8.0/ios/bin/qt-cmake -S . -B build-ios -G Xcode`
and open the generated Xcode project. Running on a real iPhone needs an Apple
developer account for code signing.

## Where data is saved

The app saves a text file named `budgy_data.txt` in the system's app-data
folder (shown in Settings). Typical locations:

- Linux: `~/.local/share/Budgy/Budgy/`
- Windows: `C:\Users\<you>\AppData\Roaming\Budgy\Budgy\`
- macOS: `~/Library/Application Support/Budgy/Budgy/`
- Android/iOS: the app's private storage

Set the environment variable `BUDGY_DATA_DIR` to use a different folder (handy
for testing). The console program uses `budgy_data.txt` in the current folder.
Both use the same format, so you can copy the file between them:

```
BUDGY 1                                   <- file label and version
150000                                    <- starting balance in cents
1                                         <- number of budgets
"Food" 5000                               <- category, monthly limit in cents
2                                         <- number of transactions
0 220000 "Paycheck" "Salary" "2026-12-02" <- 0 = income, 1 = expense
1 4275 "Groceries run" "Food" "2026-12-02"
```

## How the code fits together

- **Money is stored as whole cents** (`long long`) everywhere in C++. Text like
  `"12.50"` is turned into `1250` by `Validation::parseDollarsToCents`, and back
  into `"$12.50"` by `Validation::formatCents`. This avoids rounding errors
  from `double`.
- **Dates** are `YYYY-MM-DD` strings; monthly totals compare the `YYYY-MM` part.
- **The UI never calculates anything.** QML calls `BudgyController`, which calls
  `BudgetManager`, `AlertSystem`, and `FileStorage`, then sends a `dataChanged`
  signal so every screen refreshes.

### New Qt ideas used (short version)

| Idea | Where | What it means |
|---|---|---|
| `QObject` + `Q_OBJECT` | `BudgyController.h` | Qt base class that adds signals and properties. Qt's *moc* tool generates the extra code. |
| `Q_PROPERTY` | `BudgyController.h` | A value QML can read, like `budgy.balanceText`. `NOTIFY` tells QML when to redraw. |
| `Q_INVOKABLE` | `BudgyController.h` | A C++ function QML may call, like `budgy.addTransaction(...)`. |
| signals | `budgetAlert`, `storageError` | Messages from C++; QML reacts in `Connections { function onBudgetAlert(...) }`. |
| context property | `src/app/main.cpp` | Makes the controller visible in every QML file as `budgy`. |
| bindings | all QML | `text: budgy.balanceText` updates automatically when the value changes. |
| layouts | all QML | `ColumnLayout`/`RowLayout`/`GridLayout` arrange items and adapt to the window size. |
| `qt_add_qml_module` | `CMakeLists.txt` | Compiles the QML files into the program. |

## Changes made to the original classes

The original classes were kept and moved (with `git mv`, so history is kept)
from the repository root into `src/core/`. The console `main.cpp` moved to
`src/console/main.cpp`. Every behaviour change:

| Class | Change | Why |
|---|---|---|
| `Transaction` | Added `isValid()` | One place for the rules: amount > 0, description and category not empty, real `YYYY-MM-DD` date. |
| `Budget` | Added `setMonthlyLimitCents()` | Lets an existing budget be edited instead of duplicated. |
| `BudgetManager` | `addTransaction` now returns `bool` and rejects invalid transactions | The spec requires rejecting bad amounts, missing fields, and negative amounts. |
| `BudgetManager` | `addBudget` now **updates** an existing category's limit and returns `bool` | Before, setting "Food" twice created two Food budgets. |
| `BudgetManager` | Category names match ignoring case and extra spaces | "Food" and "food" are treated as the same category. |
| `BudgetManager` | Added `removeTransaction`, `removeBudget`, `findBudget`, `setStartingBalanceCents`, `calculateMonthlyIncomeCents`, `calculateMonthlyExpenseCents`, `clearAllData` | Needed by the Dashboard, delete, Settings, and reset features. |
| `BudgetManager` | `loadData` passes data through `addTransaction`/`addBudget` | Loaded data follows the same rules as typed data. |
| `AlertSystem` | Added `BudgetStatus` (on track / near / reached / exceeded), `getStatus`, `getStatusLabel`; `checkBudget` now says how much you are over | The Budgets screen needs a status with a label, not just one message. The original `checkBudget` signature is unchanged. |
| `FileStorage` | Validates every date and amount, explains failures with `getLastError()`, adds `fileExists()`, and saves through a temporary file | Clear load/save error reporting, and a crash during saving cannot destroy the previous save. The file format is unchanged (`BUDGY 1`), so old save files still load. |
| `main.cpp` (console) | Prints why input or loading failed; no longer loops forever if you type letters in the menu | Uses the new return values; fixes an infinite-loop bug. |
| *(new)* `Validation` | Date, month, and money helper functions | Shared by the core, console, and app. |

## Phase 2: six-month projection (planned)

Not built yet, on purpose. The core already has what a projection needs:
`calculateMonthlyIncomeCents(month)` and `calculateMonthlyExpenseCents(month)`.
A future `Forecast` class in `src/core/` can average the last few months and
project the balance forward, and `BudgyController` can expose it to a new
screen. Projections must be labelled as **estimates based on your past
transactions**, and must never promise that you will be financially okay.

## Known limitations

- Transactions can be added and deleted but not edited yet.
- Built and tested on Linux desktop with Qt 6.4. Android and iOS are set up in
  CMake but have not been built yet (they need the tools listed above).
- Category suggestions are a fixed starter list plus any categories you type.
- Single currency (US dollars) only.
