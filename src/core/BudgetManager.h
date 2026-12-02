#ifndef BUDGET_MANAGER_H
#define BUDGET_MANAGER_H

#include "Budget.h"
#include <string>
#include <vector>
#include "Transaction.h"

// Manages transactions and calculates the current balance.
class BudgetManager
{
private:
    std::vector<Budget> budgets;
    long long startingBalanceCents;
    std::vector<Transaction> transactions;

    // Returns the position of the budget for a category, or -1 if there is none.
    int findBudgetIndex(const std::string& category) const;

public:
    // Starts the budget manager with the user's starting balance.
    BudgetManager(long long startingBalanceCents);

    // Adds an income or expense to the transaction list.
    // Returns false (and adds nothing) if the transaction breaks a rule,
    // for example a zero amount or an invalid date.
    bool addTransaction(const Transaction& transaction);

    // Removes the transaction at a position in the list.
    // Returns false if the position does not exist.
    bool removeTransaction(std::size_t index);

    // Calculates the balance from the starting balance and transactions.
    long long calculateCurrentBalance() const;

    long long getStartingBalanceCents() const;
    void setStartingBalanceCents(long long newStartingBalanceCents);

    // Gives read-only access to the transaction list.
    const std::vector<Transaction>& getTransactions() const;

    // Sets the monthly limit for a category. If the category already has a
    // budget, its limit is updated instead of adding a second budget.
    // Returns false if the category is empty or the limit is not above zero.
    bool addBudget(const Budget& budget);

    // Deletes the budget for a category. Returns false if none was found.
    bool removeBudget(const std::string& category);

    // Returns a pointer to the budget for a category, or nullptr if there is
    // no budget for it. The pointer is only for reading.
    const Budget* findBudget(const std::string& category) const;

    // Total of expense transactions in one category for one month (YYYY-MM).
    long long calculateCategorySpendingCents(
        const std::string& category,
        const std::string& month
    ) const;

    // Totals of all income or all expenses for one month (YYYY-MM).
    long long calculateMonthlyIncomeCents(const std::string& month) const;
    long long calculateMonthlyExpenseCents(const std::string& month) const;

    const std::vector<Budget>& getBudgets() const;

    // Replaces all data at once, for example after loading from a file.
    // Invalid transactions and duplicate budgets are skipped.
    void loadData(
    long long loadedStartingBalanceCents,
    const std::vector<Transaction>& loadedTransactions,
    const std::vector<Budget>& loadedBudgets
    );

    // Deletes every transaction and budget and sets the starting balance to zero.
    void clearAllData();

    // True when two category names match, ignoring upper/lower case and
    // extra spaces, so "Food" and " food" count as the same category.
    static bool sameCategory(const std::string& first, const std::string& second);
};

#endif
