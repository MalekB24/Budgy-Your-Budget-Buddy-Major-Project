#include "Budget.h"

Budget::Budget(const std::string& category, long long monthlyLimitCents)
    : category(category),
      monthlyLimitCents(monthlyLimitCents)
{
}

const std::string& Budget::getCategory() const
{
    return category;
}

long long Budget::getMonthlyLimitCents() const
{
    return monthlyLimitCents;
}

void Budget::setMonthlyLimitCents(long long newLimitCents)
{
    monthlyLimitCents = newLimitCents;
}

bool Budget::hasReachedLimit(long long monthlySpentCents) const
{
    return monthlySpentCents >= monthlyLimitCents;
}

long long Budget::getRemainingCents(long long monthlySpentCents) const
{
    return monthlyLimitCents - monthlySpentCents;
}