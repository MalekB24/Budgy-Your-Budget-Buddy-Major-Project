# Budgy – Your Budget Buddy

Budgy is a personal budgeting app for phones first, with a desktop layout too.
It is our CIS 25 C++ major project. **The budgeting rules are plain C++ classes**
(`Transaction`, `Budget`, `BudgetManager`, `AlertSystem`, `FileStorage`), and the
same C++ code runs in three places:

| Front end | Where it runs | How it uses the C++ |
|---|---|---|
| **Web app (PWA)** in `web/` | iPhone Safari (Add to Home Screen), any desktop browser | C++ core compiled to **WebAssembly** with Emscripten |
| Console program | Terminal | Linked directly |
| Qt Quick app | Desktop (Linux/Windows/macOS) | Linked directly |

Budgy is a **local prototype**. Everything stays on your device: there are
no bank connections, no accounts, no cloud sync, and no payments.

| Dashboard | Over-budget alert | Budgets |
|---|---|---|
| ![Dashboard](docs/screenshots/web/dashboard.png) | ![Alert](docs/screenshots/web/alert.png) | ![Budgets](docs/screenshots/web/budgets.png) |

| First launch | Add expense | Transactions | Settings |
|---|---|---|---|
| ![Setup](docs/screenshots/web/setup.png) | ![Add](docs/screenshots/web/add-expense.png) | ![Transactions](docs/screenshots/web/transactions.png) | ![Settings](docs/screenshots/web/settings.png) |

Desktop browser (sidebar instead of the bottom tab bar):

![Desktop](docs/screenshots/web/desktop.png)

## Features

- **First launch** asks for your starting balance (or continue with $0.00) and
  explains that data stays on the device.
- **Add income or expenses** with amount, description, category, and date.
  Bad input is rejected with a clear message next to the field.
- **Current balance** is always *calculated* from the starting balance and the
  transactions. Income adds once, expenses subtract once. It is never saved
  separately, so it cannot get out of sync.
- **Dashboard**: balance, this month's income and expenses, total budget left,
  budget progress (problem budgets first), recent activity, quick actions.
- **Transactions**: full history, newest first, filter by month, category, and
  income/expense, with totals for the filter. Delete asks for confirmation.
- **Monthly budgets per category.** A limit repeats every month. Each category
  has exactly one budget; saving it again updates the limit.
- **Budget progress** for any month: spent, remaining or over, a progress bar,
  and a status: *On track*, *Near limit* (80%+), *Limit reached*, or
  *Over budget*. Each status has an icon and words, not just a colour.
  Only expenses count; income never increases spending.
- **Instant alerts.** Recording an expense that reaches or passes a category
  limit shows a warning right away. No notification permission is requested.
- **Saves automatically** and restores when reopened. Loaded data is checked;
  damaged data is kept as a backup and never silently overwritten.
- **Six-month projection** (web app): enter your expected monthly income and
  expenses and see six estimated month-end balances, starting from your
  current balance. Results are always labelled as estimates. Nothing is saved.
- **Settings**: edit the starting balance and reset all data (with confirmation).
- **Installable and offline** (web app): works offline after the first visit.

## The web app (iPhone and desktop browsers)

### How it connects to the C++ classes

`src/web/BudgyWeb.cpp` is a small C++ bridge. Emscripten compiles it together
with every file in `src/core/` into `web/src/wasm/budgy_core.wasm`. The React
app calls the bridge, and the bridge calls the real classes:

| Job | Done by |
|---|---|
| Balance, monthly income/expense totals, category spending | `BudgetManager` (C++) |
| One budget per category, update instead of duplicate | `BudgetManager::addBudget` (C++) |
| Budget status, alert messages | `AlertSystem` (C++) |
| Amount, date, and text validation | `Validation`, `Transaction::isValid` (C++) |
| Writing and checking the save file | `FileStorage` (C++) |
| Money formatting (`$1,234.56`) | `Validation::formatCents` (C++) |
| Sorting/filtering transaction history | `BudgyWeb.cpp` (C++) |
| Storing the save file text in the browser | `web/src/storage.ts` (IndexedDB) |
| Month names and date labels, screens, navigation | React/TypeScript (display only) |

The web code does **no money math**. Amounts travel from C++ as whole cents
plus formatted text.

**Saving in the browser.** Browsers cannot write normal files, so:

1. C++ `FileStorage::saveToFile` writes the usual `BUDGY 1` text into
   Emscripten's in-memory file system.
2. The bridge reads that text, and `FileStorage::loadFromFile` checks it
   loads correctly *before* it is stored. This keeps bad data from replacing a good save.
3. The text is stored in IndexedDB (the browser's on-device database).

When the app opens, the text goes back through `FileStorage::loadFromFile`.
If it fails the checks, nothing is loaded, a backup copy is kept, and the
app explains what happened. The format is the same as the console app's
`budgy_data.txt`.

### Run it on your computer

You need **Node.js 20+**. The compiled WebAssembly is committed, so you don't
need Emscripten just to run the app.

```bash
cd web
npm install
npm run dev          # open the printed http://localhost:5173 address
```

Production build and preview (this is what gets deployed):

```bash
npm run build        # type-check + build into web/dist
npm run preview      # open http://localhost:4173
```

### Rebuild the WebAssembly after changing C++

Install Emscripten once, then rebuild whenever `src/core` or `src/web` changes:

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk && ./emsdk install 4.0.10 && ./emsdk activate 4.0.10 && source ./emsdk_env.sh
cd ../Budgy-Your-Budget-Buddy-Major-Project/web
npm run build:wasm   # writes web/src/wasm/budgy_core.js and budgy_core.wasm
npm run test:engine  # tests the compiled C++ engine
```

### Tests

```bash
npm run test:engine            # 8 tests of the C++ engine running as WebAssembly
# Browser test at iPhone 13 size (Chromium) – needs Playwright:
npm i -D playwright && npx playwright install chromium
npm run build && npx vite preview --port 4173 &
npm run test:e2e               # 16 end-to-end checks incl. offline and saved-data recovery
```

### Put it online with GitHub Pages

The workflow `.github/workflows/deploy-pages.yml` compiles the C++ to
WebAssembly, builds the site, and publishes it whenever `main` changes.

1. Merge this branch into `main`.
2. On GitHub: **Settings → Pages → Build and deployment → Source: GitHub Actions**.
3. Open the **Actions** tab and wait for "Deploy to GitHub Pages" to finish (or
   run it with "Run workflow").
4. The app is at `https://<owner>.github.io/Budgy-Your-Budget-Buddy-Major-Project/`
   (for this repo: `https://malekb24.github.io/Budgy-Your-Budget-Buddy-Major-Project/`).

### Add it to your iPhone Home Screen

1. On the iPhone, open the HTTPS address above in **Safari**.
2. Tap the **Share** button (square with an arrow), then **Add to Home Screen**.
3. Keep the name "Budgy" and tap **Add**.
4. Open Budgy from the Home Screen. It opens full screen, without Safari's
   address bar, and works offline after the first load.

Data is stored per browser: the Home Screen app keeps its own data, separate
from Safari tabs. Deleting the Home Screen app deletes its data.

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
    SixMonthProjection.*    six estimated month-end balances (new)
src/web/BudgyWeb.cpp      C++ bridge for the web app (compiled to WebAssembly)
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
web/                      Web app / PWA (React + TypeScript + Vite)
    src/wasm/               compiled C++ engine (budgy_core.js + .wasm)
    src/engine.ts           typed wrapper around the C++ engine
    src/storage.ts          IndexedDB storage of the save file
    src/App.tsx, screens/, components/   user interface
    scripts/                build-wasm.sh, engine and browser tests
tests/core_tests.cpp      Checks for the core classes
.github/workflows/        CI checks and GitHub Pages deployment
docs/screenshots/         Screenshots used in this README
```

CMake builds **three separate native programs**, each with its own `main()`
(the web app is built separately with npm, see above):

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
    class SixMonthProjection {
        -long long currentBalanceCents
        -long long expectedMonthlyIncomeCents
        -long long expectedMonthlyExpenseCents
        +calculateProjectedBalances() vector~long long~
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
    SixMonthProjection ..> BudgetManager : starts from calculateCurrentBalance()
    BudgyController *-- BudgetManager
    BudgyController *-- AlertSystem
    BudgyController *-- FileStorage
```

## Building the native programs (console and Qt)

Screenshots of the Qt desktop app are in `docs/screenshots/` (the PNG files outside `web/`).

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

## Six-month projection

The web app's **Six-month projection** screen (from Home, or the sidebar on
desktop) asks for your expected monthly income and expenses.

1. React sends the two amounts, as typed, to `BudgyWebEngine::getSixMonthProjection()`
   in `src/web/BudgyWeb.cpp`.
2. That function checks them with `Validation::parseDollarsToCents` (numbers
   only, zero or more, at most two decimal places) and gets the current
   balance from `BudgetManager::calculateCurrentBalance()`.
3. `SixMonthProjection::calculateProjectedBalances()` (in `src/core/`) adds one
   month of income and subtracts one month of expenses six times, returning
   six month-end balances in integer cents.
4. The screen shows them as **estimates based on the amounts you entered**.
   Month 1 is the end of next month.

The projection does not change or save any data, and it is not in the Qt app.

## Known limitations

- Transactions can be added and deleted but not edited yet.
- The web app was tested in Chromium at iPhone 13 size and at desktop size,
  not in Safari on a real iPhone. Please try it on your phone after deploying.
- Each browser (and the iPhone Home Screen app) keeps its own data; there is
  no export/import or sync between devices yet.
- The Qt app was built and tested on Linux desktop with Qt 6.4. Its Android
  and iOS builds are set up in CMake but have not been built.
- Category suggestions are a fixed starter list plus any categories you type.
- Single currency (US dollars) only.
