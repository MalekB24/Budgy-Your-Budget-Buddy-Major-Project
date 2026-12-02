#ifndef BUDGY_CONTROLLER_H
#define BUDGY_CONTROLLER_H

// BudgyController is the only bridge between the QML screens and the C++
// core classes (BudgetManager, AlertSystem, FileStorage).
//
// New Qt ideas used here:
//  - QObject: the Qt base class that adds signals, slots, and properties.
//  - Q_OBJECT: a macro Qt needs in every QObject class. A Qt tool called
//    "moc" reads it and generates the extra code behind the scenes.
//  - Q_PROPERTY: a value QML can read, for example `budgy.balanceText`.
//    NOTIFY names the signal that tells QML to redraw when it changes.
//  - Q_INVOKABLE: a function QML is allowed to call, for example
//    `budgy.addTransaction(...)`.
//  - signals: messages the controller sends out. QML reacts with
//    handlers such as `onBudgetAlert`.
//
// QML gets plain lists (QVariantList) of small maps (QVariantMap), which
// QML reads like JavaScript objects: `modelData.amountText`.

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "AlertSystem.h"
#include "BudgetManager.h"
#include "FileStorage.h"

class BudgyController : public QObject
{
    Q_OBJECT

    // True after the user has entered a starting balance (or data was loaded).
    Q_PROPERTY(bool isSetUp READ isSetUp NOTIFY dataChanged)

    // Dashboard numbers, already formatted as dollars.
    Q_PROPERTY(QString balanceText READ balanceText NOTIFY dataChanged)
    Q_PROPERTY(bool balanceIsNegative READ balanceIsNegative NOTIFY dataChanged)
    Q_PROPERTY(QString startingBalanceText READ startingBalanceText NOTIFY dataChanged)
    Q_PROPERTY(QString startingBalanceInput READ startingBalanceInput NOTIFY dataChanged)
    Q_PROPERTY(QString currentMonthLabel READ currentMonthLabel NOTIFY dataChanged)
    Q_PROPERTY(QString monthIncomeText READ monthIncomeText NOTIFY dataChanged)
    Q_PROPERTY(QString monthExpenseText READ monthExpenseText NOTIFY dataChanged)

    // Lists shown on the screens.
    Q_PROPERTY(QVariantList transactions READ transactions NOTIFY dataChanged)
    Q_PROPERTY(QVariantList recentTransactions READ recentTransactions NOTIFY dataChanged)
    Q_PROPERTY(int transactionCount READ transactionCount NOTIFY dataChanged)
    Q_PROPERTY(QString transactionFilter READ transactionFilter WRITE setTransactionFilter NOTIFY dataChanged)

    // Budgets for the month picked on the Budgets screen (YYYY-MM).
    Q_PROPERTY(QString budgetMonth READ budgetMonth WRITE setBudgetMonth NOTIFY dataChanged)
    Q_PROPERTY(QString budgetMonthLabel READ budgetMonthLabel NOTIFY dataChanged)
    Q_PROPERTY(QVariantList budgets READ budgets NOTIFY dataChanged)
    Q_PROPERTY(QVariantList currentMonthBudgets READ currentMonthBudgets NOTIFY dataChanged)
    Q_PROPERTY(int alertCount READ alertCount NOTIFY dataChanged)
    Q_PROPERTY(int currentMonthAlertCount READ currentMonthAlertCount NOTIFY dataChanged)

    Q_PROPERTY(QStringList categories READ categories NOTIFY dataChanged)

    // Where the data file lives, and any problem found while loading it.
    Q_PROPERTY(QString dataFilePath READ dataFilePath CONSTANT)
    Q_PROPERTY(QString startupError READ startupError NOTIFY dataChanged)

public:
    explicit BudgyController(QObject* parent = nullptr);

    // ----- Actions QML can call. Each returns "" on success or an error
    // message the screen can show next to the form. -----

    Q_INVOKABLE QString completeSetup(const QString& startingBalanceText);
    Q_INVOKABLE QString addTransaction(bool isIncome,
                                       const QString& amountText,
                                       const QString& description,
                                       const QString& category,
                                       const QString& date);
    Q_INVOKABLE bool removeTransaction(int index);
    Q_INVOKABLE QString setBudget(const QString& category, const QString& limitText);
    Q_INVOKABLE bool removeBudget(const QString& category);
    Q_INVOKABLE QString setStartingBalance(const QString& amountText);
    Q_INVOKABLE void resetAllData();
    Q_INVOKABLE void showPreviousBudgetMonth();
    Q_INVOKABLE void showNextBudgetMonth();
    Q_INVOKABLE void clearStartupError();

    // Today's date as YYYY-MM-DD, used as the default in the Add form.
    Q_INVOKABLE QString todayDate() const;
    // Shifts a YYYY-MM-DD date by some days (used by "Yesterday" button).
    Q_INVOKABLE QString shiftDate(const QString& date, int days) const;

    // ----- Property getters -----
    bool isSetUp() const;
    QString balanceText() const;
    bool balanceIsNegative() const;
    QString startingBalanceText() const;
    QString startingBalanceInput() const;
    QString currentMonthLabel() const;
    QString monthIncomeText() const;
    QString monthExpenseText() const;
    QVariantList transactions() const;
    QVariantList recentTransactions() const;
    int transactionCount() const;
    QString transactionFilter() const;
    void setTransactionFilter(const QString& filter);
    QString budgetMonth() const;
    void setBudgetMonth(const QString& month);
    QString budgetMonthLabel() const;
    QVariantList budgets() const;
    QVariantList currentMonthBudgets() const;
    int alertCount() const;
    int currentMonthAlertCount() const;
    QStringList categories() const;
    QString dataFilePath() const;
    QString startupError() const;

signals:
    // Sent whenever any saved data changes, so every screen refreshes.
    void dataChanged();

    // Sent right after an expense makes a category reach or pass its limit.
    void budgetAlert(const QString& title, const QString& message);

    // Sent when saving fails, so the user is not misled into thinking
    // their data is safe.
    void storageError(const QString& message);

private:
    BudgetManager manager;
    AlertSystem alertSystem;
    FileStorage fileStorage;

    bool setUp = false;
    QString filePath;
    QString loadError;
    QString filter = "all";
    QString selectedBudgetMonth;

    void loadFromDisk();
    bool saveToDisk();
    QString currentMonth() const;
    QVariantMap transactionToMap(const Transaction& transaction, int index) const;
    QVariantList budgetsForMonth(const QString& month) const;
    int countAlerts(const QString& month) const;
    QVariantList transactionsMatching(const QString& filter, int limit) const;
    static QString monthLabel(const QString& month);
    static QString money(long long cents);
};

#endif
