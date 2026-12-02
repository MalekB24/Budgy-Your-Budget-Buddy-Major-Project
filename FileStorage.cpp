#include "FileStorage.h"

#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

bool FileStorage::saveToFile(
    const std::string& filename,
    const BudgetManager& manager
) const
{
    std::ofstream outFile(filename);

    if (!outFile)
    {
        return false;
    }

    outFile << "BUDGY 1\n";
    outFile << manager.getStartingBalanceCents() << '\n';

    const std::vector<Budget>& budgets = manager.getBudgets();
    outFile << budgets.size() << '\n';

    for (const Budget& budget : budgets)
    {
        outFile << std::quoted(budget.getCategory()) << ' '
                << budget.getMonthlyLimitCents() << '\n';
    }

    const std::vector<Transaction>& transactions = manager.getTransactions();
    outFile << transactions.size() << '\n';

    for (const Transaction& transaction : transactions)
    {
        outFile << static_cast<int>(transaction.getType()) << ' '
                << transaction.getAmountCents() << ' '
                << std::quoted(transaction.getDescription()) << ' '
                << std::quoted(transaction.getCategory()) << ' '
                << std::quoted(transaction.getDate()) << '\n';
    }

    return static_cast<bool>(outFile);
}

bool FileStorage::loadFromFile(
    const std::string& filename,
    BudgetManager& manager
) const
{
    std::ifstream inFile(filename);

    if (!inFile)
    {
        return false;
    }

    std::string fileLabel;
    int fileVersion;
    long long loadedStartingBalanceCents;
    std::size_t budgetCount;

    if (!(inFile >> fileLabel >> fileVersion) ||
        fileLabel != "BUDGY" ||
        fileVersion != 1 ||
        !(inFile >> loadedStartingBalanceCents >> budgetCount))
    {
        return false;
    }

    std::vector<Budget> loadedBudgets;

    for (std::size_t i = 0; i < budgetCount; ++i)
    {
        std::string category;
        long long limitCents;

        if (!(inFile >> std::quoted(category) >> limitCents) || limitCents < 0)
        {
            return false;
        }

        loadedBudgets.emplace_back(category, limitCents);
    }

    std::size_t transactionCount;

    if (!(inFile >> transactionCount))
    {
        return false;
    }

    std::vector<Transaction> loadedTransactions;

    for (std::size_t i = 0; i < transactionCount; ++i)
    {
        int typeNumber;
        long long amountCents;
        std::string description;
        std::string category;
        std::string date;

        if (!(inFile >> typeNumber
                     >> amountCents
                     >> std::quoted(description)
                     >> std::quoted(category)
                     >> std::quoted(date)) ||
            (typeNumber != 0 && typeNumber != 1) ||
            amountCents < 0)
        {
            return false;
        }

        TransactionType type =
            (typeNumber == 0) ? TransactionType::Income
                              : TransactionType::Expense;

        loadedTransactions.emplace_back(
            type, amountCents, description, category, date
        );
    }

    manager.loadData(
        loadedStartingBalanceCents,
        loadedTransactions,
        loadedBudgets
    );

    return true;
}