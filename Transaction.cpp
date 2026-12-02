#include "Transaction.h"

Transaction::Transaction(TransactionType transactionType,
                         long long amountCents,
                         const std::string& description,
                         const std::string& category,
                         const std::string& date)
    : type(transactionType),
      amountCents(amountCents),
      description(description),
      category(category),
      date(date)
{
}

TransactionType Transaction::getType() const
{
    return type;
}

long long Transaction::getAmountCents() const
{
    return amountCents;
}

const std::string& Transaction::getDescription() const
{
    return description;
}

const std::string& Transaction::getCategory() const
{
    return category;
}

const std::string& Transaction::getDate() const
{
    return date;
}