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

public:
    // Starts the budget manager with the user's starting balance.
    BudgetManager(long long startingBalanceCents);

    // Adds an income or expense to the transaction list.
    void addTransaction(const Transaction& transaction);

    // Calculates the balance from the starting balance and transactions.
    long long calculateCurrentBalance() const;

    long long getStartingBalanceCents() const;

    // Gives read-only access to the transaction list.
    const std::vector<Transaction>& getTransactions() const;
    void addBudget(const Budget& budget);

    long long calculateCategorySpendingCents(
        const std::string& category,
        const std::string& month
    ) const;

    const std::vector<Budget>& getBudgets() const;
    void loadData(
    long long loadedStartingBalanceCents,
    const std::vector<Transaction>& loadedTransactions,
    const std::vector<Budget>& loadedBudgets
    );
};

#endif