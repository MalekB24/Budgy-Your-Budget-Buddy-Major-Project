// Simple checks for the Budgy core classes. No test framework is needed:
// each CHECK prints a message if something is wrong, and the program
// returns 1 if any check failed. Run it with `ctest` or directly.

#include "AlertSystem.h"
#include "Budget.h"
#include "BudgetManager.h"
#include "FileStorage.h"
#include "SixMonthProjection.h"
#include "Transaction.h"
#include "Validation.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int failures = 0;

void check(bool condition, const std::string& description)
{
    if (!condition)
    {
        std::cout << "FAILED: " << description << '\n';
        ++failures;
    }
}

void testValidation()
{
    check(Validation::isValidDate("2026-12-02"), "normal date is valid");
    check(Validation::isValidDate("2024-02-29"), "leap day is valid");
    check(!Validation::isValidDate("2026-02-29"), "non-leap Feb 29 is invalid");
    check(!Validation::isValidDate("2026-13-01"), "month 13 is invalid");
    check(!Validation::isValidDate("2026-1-01"), "missing zero is invalid");
    check(!Validation::isValidDate(""), "empty date is invalid");
    check(Validation::isValidMonth("2026-12"), "YYYY-MM month is valid");
    check(!Validation::isValidMonth("2026-00"), "month 00 is invalid");

    long long cents = 0;
    check(Validation::parseDollarsToCents("12.5", cents) && cents == 1250, "12.5 -> 1250");
    check(Validation::parseDollarsToCents("$1,200.05", cents) && cents == 120005, "$1,200.05");
    check(Validation::parseDollarsToCents("0.1", cents) && cents == 10, "0.1 -> 10 cents");
    check(!Validation::parseDollarsToCents("1.234", cents), "three decimals rejected");
    check(!Validation::parseDollarsToCents("abc", cents), "letters rejected");
    check(!Validation::parseDollarsToCents("", cents), "empty rejected");
    check(!Validation::parseDollarsToCents("-5", cents), "negative rejected by default");
    check(Validation::parseDollarsToCents("-5", cents, true) && cents == -500,
          "negative allowed for starting balance");

    check(Validation::formatCents(123456) == "$1,234.56", "format thousands");
    check(Validation::formatCents(-500) == "-$5.00", "format negative");
    check(Validation::formatCents(7) == "$0.07", "format small");
}

void testManager()
{
    BudgetManager manager(10000); // $100.00

    check(manager.addTransaction(Transaction(TransactionType::Income, 5000, "Pay", "Salary", "2026-12-01")),
          "valid income added");
    check(manager.addTransaction(Transaction(TransactionType::Expense, 2000, "Lunch", "Food", "2026-12-02")),
          "valid expense added");
    check(!manager.addTransaction(Transaction(TransactionType::Expense, 0, "Zero", "Food", "2026-12-02")),
          "zero amount rejected");
    check(!manager.addTransaction(Transaction(TransactionType::Expense, -5, "Neg", "Food", "2026-12-02")),
          "negative amount rejected");
    check(!manager.addTransaction(Transaction(TransactionType::Expense, 100, "", "Food", "2026-12-02")),
          "empty description rejected");
    check(!manager.addTransaction(Transaction(TransactionType::Expense, 100, "X", "Food", "12/02/2026")),
          "bad date format rejected");

    check(manager.getTransactions().size() == 2, "only valid transactions stored");
    check(manager.calculateCurrentBalance() == 13000, "balance = 100 + 50 - 20");
    check(manager.calculateMonthlyIncomeCents("2026-12") == 5000, "monthly income");
    check(manager.calculateMonthlyExpenseCents("2026-12") == 2000, "monthly expense");
    check(manager.calculateMonthlyExpenseCents("2026-11") == 0, "other month is empty");

    // One budget per category: setting it again updates instead of duplicating.
    check(manager.addBudget(Budget("Food", 3000)), "budget added");
    check(manager.addBudget(Budget("food", 2500)), "budget updated (case-insensitive)");
    check(manager.getBudgets().size() == 1, "no duplicate budget");
    check(manager.findBudget("Food")->getMonthlyLimitCents() == 2500, "limit updated");
    check(!manager.addBudget(Budget("Fun", 0)), "zero limit rejected");

    check(manager.calculateCategorySpendingCents("FOOD", "2026-12") == 2000,
          "category spending matches any case");

    check(manager.removeTransaction(0), "remove first transaction");
    check(manager.calculateCurrentBalance() == 8000, "balance after removal");
    check(!manager.removeTransaction(99), "remove out of range fails");
}

void testAlerts()
{
    AlertSystem alerts;
    Budget food("Food", 10000);

    check(alerts.getStatus(food, 5000) == BudgetStatus::OnTrack, "50% on track");
    check(alerts.getStatus(food, 8000) == BudgetStatus::NearLimit, "80% near limit");
    check(alerts.getStatus(food, 10000) == BudgetStatus::Reached, "100% reached");
    check(alerts.getStatus(food, 10001) == BudgetStatus::Exceeded, "over 100% exceeded");
    check(alerts.checkBudget(food, 9999).empty(), "no alert below limit");
    check(!alerts.checkBudget(food, 10000).empty(), "alert at limit");
    check(alerts.checkBudget(food, 12000).find("$20.00 over") != std::string::npos,
          "exceeded message says how much over");
}

void testFileStorage()
{
    const std::string filename = "budgy_test_data.txt";
    FileStorage storage;

    BudgetManager original(2500);
    original.addTransaction(Transaction(TransactionType::Expense, 1999,
                                        "Movie \"night\"", "Entertainment", "2026-11-30"));
    original.addBudget(Budget("Entertainment", 5000));

    check(storage.saveToFile(filename, original), "save works");

    BudgetManager loaded(0);
    check(storage.loadFromFile(filename, loaded), "load works");
    check(loaded.getStartingBalanceCents() == 2500, "starting balance restored");
    check(loaded.getTransactions().size() == 1, "transactions restored");
    check(loaded.getTransactions()[0].getDescription() == "Movie \"night\"", "quotes survive");
    check(loaded.getBudgets().size() == 1, "budgets restored");
    check(loaded.calculateCurrentBalance() == 501, "balance recalculated, not stored");

    // A damaged file must be rejected and must not change the manager.
    {
        std::ofstream bad(filename);
        bad << "BUDGY 1\n100\n0\n1\n1 500 \"Lunch\" \"Food\" \"2026-99-01\"\n";
    }
    check(!storage.loadFromFile(filename, loaded), "bad date in file rejected");
    check(!storage.getLastError().empty(), "error message given");
    check(loaded.getStartingBalanceCents() == 2500, "failed load leaves data unchanged");

    std::remove(filename.c_str());
    check(!storage.loadFromFile(filename, loaded), "missing file reports failure");
    check(!storage.fileExists(filename), "fileExists false for missing file");
}

void testSixMonthProjection()
{
    // $1,000.00 now, $2,500.00 income and $2,000.00 expenses each month.
    SixMonthProjection growing(100000, 250000, 200000);
    std::vector<long long> balances = growing.calculateProjectedBalances();
    check(balances.size() == 6, "projection has six months");
    check(balances[0] == 150000, "month 1 = 1000 + 2500 - 2000");
    check(balances[5] == 400000, "month 6 = 1000 + 6 x 500");

    // Uses the real current balance from BudgetManager, as the app does.
    BudgetManager manager(10000);
    manager.addTransaction(Transaction(TransactionType::Income, 5000, "Pay", "Salary", "2026-12-01"));
    manager.addTransaction(Transaction(TransactionType::Expense, 2000, "Lunch", "Food", "2026-12-02"));
    SixMonthProjection fromManager(manager.calculateCurrentBalance(), 1000, 1500);
    std::vector<long long> fromManagerBalances = fromManager.calculateProjectedBalances();
    check(fromManagerBalances[0] == 12500, "starts from calculateCurrentBalance()");
    check(fromManagerBalances[5] == 10000, "falls $5.00 per month");

    // Expenses above income can take the estimate below zero.
    SixMonthProjection shrinking(10000, 0, 3000);
    std::vector<long long> shrinkingBalances = shrinking.calculateProjectedBalances();
    check(shrinkingBalances[3] == -2000, "estimate can go negative");
    check(shrinkingBalances[5] == -8000, "month 6 = 100 - 6 x 30");

    // Exact cents: ten cents a month for six months is exactly 60 cents.
    SixMonthProjection cents(0, 10, 0);
    check(cents.calculateProjectedBalances()[5] == 60, "no rounding errors");

    // Equal income and expenses keep the balance flat.
    SixMonthProjection flat(-4050, 120000, 120000);
    std::vector<long long> flatBalances = flat.calculateProjectedBalances();
    check(flatBalances[0] == -4050 && flatBalances[5] == -4050, "flat when income equals expenses");
}

int main()
{
    testValidation();
    testManager();
    testAlerts();
    testFileStorage();
    testSixMonthProjection();

    if (failures == 0)
    {
        std::cout << "All Budgy core tests passed.\n";
        return 0;
    }
    std::cout << failures << " check(s) failed.\n";
    return 1;
}
