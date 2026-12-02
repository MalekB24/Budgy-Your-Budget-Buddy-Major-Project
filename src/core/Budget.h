#ifndef BUDGET_H
#define BUDGET_H

#include <string>

// Stores a spending limit for one category, such as food or transportation.
class Budget
{
private:
    std::string category;
    long long monthlyLimitCents;

public:
    Budget(const std::string& category, long long monthlyLimitCents);

    const std::string& getCategory() const;
    long long getMonthlyLimitCents() const;

    // Changes the limit. Used when the user edits an existing budget so the
    // category keeps only one budget instead of getting a duplicate.
    void setMonthlyLimitCents(long long newLimitCents);

    // Checks whether monthly spending has reached the limit.
    bool hasReachedLimit(long long monthlySpentCents) const;

    // Returns the amount left; this can be negative if spending is over budget.
    long long getRemainingCents(long long monthlySpentCents) const;
};

#endif