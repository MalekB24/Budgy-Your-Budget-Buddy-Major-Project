#include "BudgyController.h"

#include "Validation.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>
#include <vector>

namespace
{
    // Categories offered in the app even before the user has used them.
    const QStringList defaultCategories = {
        "Food", "Groceries", "Transportation", "Housing", "Bills",
        "Entertainment", "Shopping", "Health", "Education", "Salary", "Other"
    };

    // Converts between Qt's QString and the std::string used by the core.
    std::string toStd(const QString& text)
    {
        return text.toStdString();
    }

    QString toQt(const std::string& text)
    {
        return QString::fromStdString(text);
    }
}

BudgyController::BudgyController(QObject* parent)
    : QObject(parent),
      manager(0)
{
    // Pick a folder the operating system gives each app for its own data.
    // The BUDGY_DATA_DIR environment variable can override it (handy for testing).
    QString folder = qEnvironmentVariable("BUDGY_DATA_DIR");
    if (folder.isEmpty())
    {
        folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }
    QDir().mkpath(folder);
    filePath = QDir(folder).filePath("budgy_data.txt");

    selectedBudgetMonth = currentMonth();
    loadFromDisk();
}

// ---------------------------------------------------------------------------
// Loading and saving
// ---------------------------------------------------------------------------

void BudgyController::loadFromDisk()
{
    if (!fileStorage.fileExists(toStd(filePath)))
    {
        setUp = false; // first launch: the setup screen will ask for a balance
        return;
    }

    if (fileStorage.loadFromFile(toStd(filePath), manager))
    {
        setUp = true;
        return;
    }

    // The file exists but is damaged. Keep a copy instead of overwriting it,
    // tell the user, and start fresh.
    QString backupPath = filePath + ".damaged";
    QFile::remove(backupPath);
    QFile::copy(filePath, backupPath);

    loadError = "Your saved data could not be loaded (" +
                toQt(fileStorage.getLastError()) +
                ") A copy was kept at " + backupPath +
                ". Budgy will start with a new budget.";
    manager.clearAllData();
    setUp = false;
}

bool BudgyController::saveToDisk()
{
    if (fileStorage.saveToFile(toStd(filePath), manager))
    {
        return true;
    }

    emit storageError("Budgy could not save your data. " +
                      toQt(fileStorage.getLastError()));
    return false;
}

// ---------------------------------------------------------------------------
// Actions called from QML
// ---------------------------------------------------------------------------

QString BudgyController::completeSetup(const QString& startingBalanceText)
{
    long long cents = 0;
    if (!Validation::parseDollarsToCents(toStd(startingBalanceText), cents, true))
    {
        return "Enter your balance as a number, for example 1250 or 1250.75.";
    }

    manager.clearAllData();
    manager.setStartingBalanceCents(cents);
    setUp = true;
    saveToDisk();
    emit dataChanged();
    return "";
}

QString BudgyController::addTransaction(bool isIncome,
                                        const QString& amountText,
                                        const QString& description,
                                        const QString& category,
                                        const QString& date)
{
    // Check each field so the user gets a specific message.
    long long cents = 0;
    if (!Validation::parseDollarsToCents(toStd(amountText), cents) || cents <= 0)
    {
        return "Enter an amount above $0.00, with at most two decimal places.";
    }
    if (description.trimmed().isEmpty())
    {
        return "Enter a short description, such as \"Lunch\" or \"Paycheck\".";
    }
    if (category.trimmed().isEmpty())
    {
        return "Choose or type a category.";
    }
    if (!Validation::isValidDate(toStd(date.trimmed())))
    {
        return "Enter a real date in the form YYYY-MM-DD, such as " + todayDate() + ".";
    }

    TransactionType type = isIncome ? TransactionType::Income : TransactionType::Expense;
    Transaction transaction(type, cents,
                            toStd(description.trimmed()),
                            toStd(category.trimmed()),
                            toStd(date.trimmed()));

    // BudgetManager applies the same rules again; this is the final say.
    if (!manager.addTransaction(transaction))
    {
        return "This transaction is not valid.";
    }

    saveToDisk();
    emit dataChanged();

    // After an expense, ask AlertSystem whether this category's budget for
    // that month is now reached or exceeded.
    if (!isIncome)
    {
        const Budget* budget = manager.findBudget(transaction.getCategory());
        if (budget != nullptr)
        {
            std::string month = Validation::monthOf(transaction.getDate());
            long long spent = manager.calculateCategorySpendingCents(budget->getCategory(), month);
            std::string message = alertSystem.checkBudget(*budget, spent);

            if (!message.empty())
            {
                BudgetStatus status = alertSystem.getStatus(*budget, spent);
                emit budgetAlert(toQt(alertSystem.getStatusLabel(status)) + ": " +
                                     toQt(budget->getCategory()),
                                 toQt(message));
            }
        }
    }

    return "";
}

bool BudgyController::removeTransaction(int index)
{
    if (index < 0 || !manager.removeTransaction(static_cast<std::size_t>(index)))
    {
        return false;
    }
    saveToDisk();
    emit dataChanged();
    return true;
}

QString BudgyController::setBudget(const QString& category, const QString& limitText)
{
    if (category.trimmed().isEmpty())
    {
        return "Choose or type a category.";
    }

    long long cents = 0;
    if (!Validation::parseDollarsToCents(toStd(limitText), cents) || cents <= 0)
    {
        return "Enter a monthly limit above $0.00.";
    }

    // addBudget updates the limit if this category already has a budget.
    if (!manager.addBudget(Budget(toStd(category.trimmed()), cents)))
    {
        return "This budget is not valid.";
    }

    saveToDisk();
    emit dataChanged();
    return "";
}

bool BudgyController::removeBudget(const QString& category)
{
    if (!manager.removeBudget(toStd(category)))
    {
        return false;
    }
    saveToDisk();
    emit dataChanged();
    return true;
}

QString BudgyController::setStartingBalance(const QString& amountText)
{
    long long cents = 0;
    if (!Validation::parseDollarsToCents(toStd(amountText), cents, true))
    {
        return "Enter the balance as a number, for example 1250 or -40.50.";
    }

    manager.setStartingBalanceCents(cents);
    saveToDisk();
    emit dataChanged();
    return "";
}

void BudgyController::resetAllData()
{
    manager.clearAllData();
    QFile::remove(filePath);
    setUp = false;
    loadError.clear();
    selectedBudgetMonth = currentMonth();
    filter = "all";
    emit dataChanged();
}

void BudgyController::showPreviousBudgetMonth()
{
    QDate first = QDate::fromString(selectedBudgetMonth + "-01", "yyyy-MM-dd");
    setBudgetMonth(first.addMonths(-1).toString("yyyy-MM"));
}

void BudgyController::showNextBudgetMonth()
{
    QDate first = QDate::fromString(selectedBudgetMonth + "-01", "yyyy-MM-dd");
    setBudgetMonth(first.addMonths(1).toString("yyyy-MM"));
}

void BudgyController::clearStartupError()
{
    loadError.clear();
    emit dataChanged();
}

QString BudgyController::todayDate() const
{
    return QDate::currentDate().toString("yyyy-MM-dd");
}

QString BudgyController::shiftDate(const QString& date, int days) const
{
    QDate parsed = QDate::fromString(date, "yyyy-MM-dd");
    if (!parsed.isValid())
    {
        parsed = QDate::currentDate();
    }
    return parsed.addDays(days).toString("yyyy-MM-dd");
}

// ---------------------------------------------------------------------------
// Property getters
// ---------------------------------------------------------------------------

bool BudgyController::isSetUp() const
{
    return setUp;
}

QString BudgyController::balanceText() const
{
    return money(manager.calculateCurrentBalance());
}

bool BudgyController::balanceIsNegative() const
{
    return manager.calculateCurrentBalance() < 0;
}

QString BudgyController::startingBalanceText() const
{
    return money(manager.getStartingBalanceCents());
}

QString BudgyController::startingBalanceInput() const
{
    // Plain number for an edit box, for example "1250.00".
    long long cents = manager.getStartingBalanceCents();
    QString sign = cents < 0 ? "-" : "";
    long long positive = cents < 0 ? -cents : cents;
    return sign + QString::number(positive / 100) + "." +
           QString::number(positive % 100).rightJustified(2, '0');
}

QString BudgyController::currentMonthLabel() const
{
    return monthLabel(currentMonth());
}

QString BudgyController::monthIncomeText() const
{
    return money(manager.calculateMonthlyIncomeCents(toStd(currentMonth())));
}

QString BudgyController::monthExpenseText() const
{
    return money(manager.calculateMonthlyExpenseCents(toStd(currentMonth())));
}

QVariantList BudgyController::transactions() const
{
    return transactionsMatching(filter, -1);
}

QVariantList BudgyController::recentTransactions() const
{
    return transactionsMatching("all", 5);
}

int BudgyController::transactionCount() const
{
    return static_cast<int>(manager.getTransactions().size());
}

QString BudgyController::transactionFilter() const
{
    return filter;
}

void BudgyController::setTransactionFilter(const QString& newFilter)
{
    if (newFilter == filter)
    {
        return;
    }
    filter = newFilter;
    emit dataChanged();
}

QString BudgyController::budgetMonth() const
{
    return selectedBudgetMonth;
}

void BudgyController::setBudgetMonth(const QString& month)
{
    if (month == selectedBudgetMonth || !Validation::isValidMonth(toStd(month)))
    {
        return;
    }
    selectedBudgetMonth = month;
    emit dataChanged();
}

QString BudgyController::budgetMonthLabel() const
{
    return monthLabel(selectedBudgetMonth);
}

QVariantList BudgyController::budgets() const
{
    return budgetsForMonth(selectedBudgetMonth);
}

QVariantList BudgyController::currentMonthBudgets() const
{
    return budgetsForMonth(currentMonth());
}

int BudgyController::alertCount() const
{
    return countAlerts(selectedBudgetMonth);
}

int BudgyController::currentMonthAlertCount() const
{
    return countAlerts(currentMonth());
}

int BudgyController::countAlerts(const QString& month) const
{
    int count = 0;
    for (const Budget& budget : manager.getBudgets())
    {
        long long spent = manager.calculateCategorySpendingCents(budget.getCategory(), toStd(month));
        if (budget.hasReachedLimit(spent))
        {
            ++count;
        }
    }
    return count;
}

QStringList BudgyController::categories() const
{
    QStringList result = defaultCategories;

    // Add categories the user typed themselves, without duplicates.
    auto addIfNew = [&result](const std::string& name) {
        QString category = toQt(name);
        bool found = false;
        for (const QString& existing : result)
        {
            if (BudgetManager::sameCategory(toStd(existing), name))
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            result.append(category);
        }
    };

    for (const Budget& budget : manager.getBudgets())
    {
        addIfNew(budget.getCategory());
    }
    for (const Transaction& transaction : manager.getTransactions())
    {
        addIfNew(transaction.getCategory());
    }
    return result;
}

QString BudgyController::dataFilePath() const
{
    return filePath;
}

QString BudgyController::startupError() const
{
    return loadError;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

QString BudgyController::currentMonth() const
{
    return QDate::currentDate().toString("yyyy-MM");
}

QString BudgyController::monthLabel(const QString& month)
{
    QDate first = QDate::fromString(month + "-01", "yyyy-MM-dd");
    return QLocale().toString(first, "MMMM yyyy");
}

QString BudgyController::money(long long cents)
{
    return toQt(Validation::formatCents(cents));
}

QVariantMap BudgyController::transactionToMap(const Transaction& transaction, int index) const
{
    bool isIncome = transaction.getType() == TransactionType::Income;
    QDate date = QDate::fromString(toQt(transaction.getDate()), "yyyy-MM-dd");

    QVariantMap map;
    map["index"] = index;
    map["isIncome"] = isIncome;
    map["typeLabel"] = isIncome ? "Income" : "Expense";
    map["amountText"] = (isIncome ? "+" : "−") + money(transaction.getAmountCents());
    map["description"] = toQt(transaction.getDescription());
    map["category"] = toQt(transaction.getCategory());
    map["date"] = toQt(transaction.getDate());
    map["dateLabel"] = QLocale().toString(date, "MMM d, yyyy");
    map["monthLabel"] = monthLabel(toQt(Validation::monthOf(transaction.getDate())));
    return map;
}

QVariantList BudgyController::transactionsMatching(const QString& wanted, int limit) const
{
    const std::vector<Transaction>& all = manager.getTransactions();

    // Make a list of positions, newest entry first...
    std::vector<int> order;
    for (int i = static_cast<int>(all.size()) - 1; i >= 0; --i)
    {
        order.push_back(i);
    }
    // ...then sort by date, newest date first. stable_sort keeps the
    // "newest entry first" order for transactions on the same day.
    std::stable_sort(order.begin(), order.end(), [&all](int a, int b) {
        return all[static_cast<std::size_t>(a)].getDate() >
               all[static_cast<std::size_t>(b)].getDate();
    });

    QVariantList result;
    for (int index : order)
    {
        const Transaction& transaction = all[static_cast<std::size_t>(index)];
        bool isIncome = transaction.getType() == TransactionType::Income;

        if ((wanted == "income" && !isIncome) || (wanted == "expense" && isIncome))
        {
            continue;
        }

        result.append(transactionToMap(transaction, index));

        if (limit > 0 && result.size() >= limit)
        {
            break;
        }
    }
    return result;
}

QVariantList BudgyController::budgetsForMonth(const QString& month) const
{
    QVariantList result;

    for (const Budget& budget : manager.getBudgets())
    {
        long long spent = manager.calculateCategorySpendingCents(budget.getCategory(), toStd(month));
        long long remaining = budget.getRemainingCents(spent);
        BudgetStatus status = alertSystem.getStatus(budget, spent);

        // Percent used, as a whole number. Can go above 100 when over budget.
        long long percent = spent * 100 / budget.getMonthlyLimitCents();

        QString statusKey = "ontrack";
        if (status == BudgetStatus::NearLimit) statusKey = "near";
        if (status == BudgetStatus::Reached) statusKey = "reached";
        if (status == BudgetStatus::Exceeded) statusKey = "exceeded";

        QVariantMap map;
        map["category"] = toQt(budget.getCategory());
        map["limitText"] = money(budget.getMonthlyLimitCents());
        map["limitInput"] = QString::number(budget.getMonthlyLimitCents() / 100.0, 'f', 2);
        map["spentText"] = money(spent);
        map["remainingText"] = remaining >= 0 ? money(remaining) + " left"
                                              : money(-remaining) + " over";
        map["percent"] = static_cast<int>(percent);
        map["progress"] = std::min(1.0, static_cast<double>(spent) /
                                            static_cast<double>(budget.getMonthlyLimitCents()));
        map["status"] = statusKey;
        map["statusLabel"] = toQt(alertSystem.getStatusLabel(status));
        map["isAlert"] = (status == BudgetStatus::Reached || status == BudgetStatus::Exceeded);
        map["alertMessage"] = toQt(alertSystem.checkBudget(budget, spent));
        result.append(map);
    }
    return result;
}
