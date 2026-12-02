#include "BudgetManager.h"
#include "Validation.h"

#include <cctype>

BudgetManager::BudgetManager(long long startingBalanceCents)
    : startingBalanceCents(startingBalanceCents)
{
}

bool BudgetManager::addTransaction(const Transaction& transaction)
{
    if (!transaction.isValid())
    {
        return false;
    }

    transactions.push_back(transaction);
    return true;
}

bool BudgetManager::removeTransaction(std::size_t index)
{
    if (index >= transactions.size())
    {
        return false;
    }

    transactions.erase(transactions.begin() + static_cast<long>(index));
    return true;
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

void BudgetManager::setStartingBalanceCents(long long newStartingBalanceCents)
{
    startingBalanceCents = newStartingBalanceCents;
}

const std::vector<Transaction>& BudgetManager::getTransactions() const
{
    return transactions;
}

bool BudgetManager::sameCategory(const std::string& first, const std::string& second)
{
    std::string a = Validation::trim(first);
    std::string b = Validation::trim(second);

    if (a.size() != b.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < a.size(); ++i)
    {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i])))
        {
            return false;
        }
    }
    return true;
}

int BudgetManager::findBudgetIndex(const std::string& category) const
{
    for (std::size_t i = 0; i < budgets.size(); ++i)
    {
        if (sameCategory(budgets[i].getCategory(), category))
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool BudgetManager::addBudget(const Budget& budget)
{
    if (Validation::trim(budget.getCategory()).empty() ||
        budget.getMonthlyLimitCents() <= 0)
    {
        return false;
    }

    int index = findBudgetIndex(budget.getCategory());

    if (index >= 0)
    {
        // The category already has a budget: update it instead of adding a duplicate.
        budgets[static_cast<std::size_t>(index)].setMonthlyLimitCents(
            budget.getMonthlyLimitCents());
    }
    else
    {
        budgets.push_back(budget);
    }
    return true;
}

bool BudgetManager::removeBudget(const std::string& category)
{
    int index = findBudgetIndex(category);

    if (index < 0)
    {
        return false;
    }

    budgets.erase(budgets.begin() + index);
    return true;
}

const Budget* BudgetManager::findBudget(const std::string& category) const
{
    int index = findBudgetIndex(category);

    if (index < 0)
    {
        return nullptr;
    }
    return &budgets[static_cast<std::size_t>(index)];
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
            sameCategory(transaction.getCategory(), category) &&
            Validation::monthOf(transaction.getDate()) == month)
        {
            totalSpentCents += transaction.getAmountCents();
        }
    }

    return totalSpentCents;
}

long long BudgetManager::calculateMonthlyIncomeCents(const std::string& month) const
{
    long long total = 0;

    for (const Transaction& transaction : transactions)
    {
        if (transaction.getType() == TransactionType::Income &&
            Validation::monthOf(transaction.getDate()) == month)
        {
            total += transaction.getAmountCents();
        }
    }
    return total;
}

long long BudgetManager::calculateMonthlyExpenseCents(const std::string& month) const
{
    long long total = 0;

    for (const Transaction& transaction : transactions)
    {
        if (transaction.getType() == TransactionType::Expense &&
            Validation::monthOf(transaction.getDate()) == month)
        {
            total += transaction.getAmountCents();
        }
    }
    return total;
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
    clearAllData();
    startingBalanceCents = loadedStartingBalanceCents;

    // Going through addTransaction and addBudget applies the same rules
    // as when the user types the data in.
    for (const Transaction& transaction : loadedTransactions)
    {
        addTransaction(transaction);
    }
    for (const Budget& budget : loadedBudgets)
    {
        addBudget(budget);
    }
}

void BudgetManager::clearAllData()
{
    startingBalanceCents = 0;
    transactions.clear();
    budgets.clear();
}
