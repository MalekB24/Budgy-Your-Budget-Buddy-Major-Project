#include "FileStorage.h"

#include <cstdio>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

bool FileStorage::saveToFile(
    const std::string& filename,
    const BudgetManager& manager
) const
{
    lastError.clear();

    // Write to a temporary file first. If something goes wrong halfway, the
    // previous save is still safe in the real file.
    const std::string tempFilename = filename + ".tmp";
    std::ofstream outFile(tempFilename);

    if (!outFile)
    {
        lastError = "Could not open " + tempFilename + " for writing.";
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

    outFile.close();

    if (!outFile)
    {
        lastError = "Writing " + tempFilename + " failed (is the disk full?).";
        std::remove(tempFilename.c_str());
        return false;
    }

    // Replace the old file with the new one. std::rename cannot replace an
    // existing file on every system, so remove the old one first.
    std::remove(filename.c_str());

    if (std::rename(tempFilename.c_str(), filename.c_str()) != 0)
    {
        lastError = "Could not replace " + filename + " with the new save.";
        return false;
    }

    return true;
}

bool FileStorage::loadFromFile(
    const std::string& filename,
    BudgetManager& manager
) const
{
    lastError.clear();
    std::ifstream inFile(filename);

    if (!inFile)
    {
        lastError = "Could not open " + filename + ".";
        return false;
    }

    std::string fileLabel;
    int fileVersion;
    long long loadedStartingBalanceCents;
    std::size_t budgetCount;

    if (!(inFile >> fileLabel >> fileVersion) ||
        fileLabel != "BUDGY" ||
        fileVersion != 1)
    {
        lastError = "The file is not a Budgy version 1 save file.";
        return false;
    }

    if (!(inFile >> loadedStartingBalanceCents >> budgetCount))
    {
        lastError = "The starting balance or budget count is missing.";
        return false;
    }

    std::vector<Budget> loadedBudgets;

    for (std::size_t i = 0; i < budgetCount; ++i)
    {
        std::string category;
        long long limitCents;

        if (!(inFile >> std::quoted(category) >> limitCents) ||
            category.empty() || limitCents <= 0)
        {
            lastError = "Budget number " + std::to_string(i + 1) + " is damaged.";
            return false;
        }

        loadedBudgets.emplace_back(category, limitCents);
    }

    std::size_t transactionCount;

    if (!(inFile >> transactionCount))
    {
        lastError = "The transaction count is missing.";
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
            (typeNumber != 0 && typeNumber != 1))
        {
            lastError = "Transaction number " + std::to_string(i + 1) + " is damaged.";
            return false;
        }

        TransactionType type =
            (typeNumber == 0) ? TransactionType::Income
                              : TransactionType::Expense;

        Transaction transaction(type, amountCents, description, category, date);

        // Same rules as typing a new transaction: positive amount,
        // a description and category, and a real YYYY-MM-DD date.
        if (!transaction.isValid())
        {
            lastError = "Transaction number " + std::to_string(i + 1) +
                        " has an invalid amount, date, or missing text.";
            return false;
        }

        loadedTransactions.push_back(transaction);
    }

    // Only change the manager after the whole file has been checked.
    manager.loadData(
        loadedStartingBalanceCents,
        loadedTransactions,
        loadedBudgets
    );

    return true;
}

bool FileStorage::fileExists(const std::string& filename) const
{
    std::ifstream inFile(filename);
    return static_cast<bool>(inFile);
}

const std::string& FileStorage::getLastError() const
{
    return lastError;
}
