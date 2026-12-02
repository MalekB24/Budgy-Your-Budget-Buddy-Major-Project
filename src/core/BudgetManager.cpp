#include "BudgetManager.h"

BudgetManager::BudgetManager(long long startingBalanceCents)
    : startingBalanceCents(startingBalanceCents)
{
}

void BudgetManager::addTransaction(const Transaction& transaction)
{
    transactions.push_back(transaction);
}

long long BudgetManager::calculateCurrentBalance() const
{
    long long currentBalance = startingBalanceCents;

    for (const Transaction& transaction : transactions)
    {
        if (transaction.getType() == TransactionType::Income)
        {
            currentBalance += transaction.getAmountCents();
        }
        else
        {
            currentBalance -= transaction.getAmountCents();
        }
    }

    return currentBalance;
}

long long BudgetManager::getStartingBalanceCents() const
{
    return startingBalanceCents;
}

const std::vector<Transaction>& BudgetManager::getTransactions() const
{
    return transactions;
}
void BudgetManager::addBudget(const Budget& budget)
{
    budgets.push_back(budget);
}

long long BudgetManager::calculateCategorySpendingCents(
    const std::string& category,
    const std::string& month
) const
{
    long long totalSpentCents = 0;

    for (const Transaction& transaction : transactions)
    {
        if (transaction.getType() == TransactionType::Expense &&
            transaction.getCategory() == category &&
            transaction.getDate().substr(0, 7) == month)
        {
            totalSpentCents += transaction.getAmountCents();
        }
    }

    return totalSpentCents;
}

const std::vector<Budget>& BudgetManager::getBudgets() const
{
    return budgets;
}
void BudgetManager::loadData(
    long long loadedStartingBalanceCents,
    const std::vector<Transaction>& loadedTransactions,
    const std::vector<Budget>& loadedBudgets
)
{
    startingBalanceCents = loadedStartingBalanceCents;
    transactions = loadedTransactions;
    budgets = loadedBudgets;
}