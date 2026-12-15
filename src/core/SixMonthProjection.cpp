#include "SixMonthProjection.h"

SixMonthProjection::SixMonthProjection(long long currentBalanceCents,
                                       long long expectedMonthlyIncomeCents,
                                       long long expectedMonthlyExpenseCents)
    : currentBalanceCents(currentBalanceCents),
      expectedMonthlyIncomeCents(expectedMonthlyIncomeCents),
      expectedMonthlyExpenseCents(expectedMonthlyExpenseCents)
{
}

std::vector<long long> SixMonthProjection::calculateProjectedBalances() const
{
    std::vector<long long> balances;
    long long balance = currentBalanceCents;

    for (int month = 1; month <= monthCount; ++month)
    {
        balance += expectedMonthlyIncomeCents;
        balance -= expectedMonthlyExpenseCents;
        balances.push_back(balance);
    }
    return balances;
}
