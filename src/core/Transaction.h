#ifndef TRANSACTION_H
#define TRANSACTION_H
#include <string>

// Describes whether money is added or spent.
enum class TransactionType
{
    Income,
    Expense
};

// Stores the details of one income or expense.
class Transaction
{
private:
    TransactionType type;
    long long amountCents; // Positive amount, stored in cents
    std::string description;
    std::string category;
    std::string date; // Format: YYYY-MM-DD

public:
    // Creates a transaction with its type, amount, and details.
    Transaction(TransactionType transactionType,
                long long amountCents,
                const std::string& description,
                const std::string& category,
                const std::string& date);

    TransactionType getType() const;
    long long getAmountCents() const;
    const std::string& getDescription() const;
    const std::string& getCategory() const;
    const std::string& getDate() const;

    // Checks the business rules for a transaction: the amount must be more
    // than zero, the description and category cannot be empty, and the date
    // must be a real YYYY-MM-DD date.
    bool isValid() const;
};
#endif