#ifndef ALERT_SYSTEM_H
#define ALERT_SYSTEM_H

#include "Budget.h"
#include <string>

// How close a category is to its monthly limit.
enum class BudgetStatus
{
    OnTrack,   // spent less than 80% of the limit
    NearLimit, // spent 80% or more, but still under the limit
    Reached,   // spent exactly the limit
    Exceeded   // spent more than the limit
};

// Creates a warning message when spending reaches a budget limit.
class AlertSystem
{
public:
    // Spending at or above this percent of the limit counts as "near the limit".
    static const int nearLimitPercent = 80;

    // Returns an alert message, or an empty string if the limit has not been reached.
    std::string checkBudget(
        const Budget& budget,
        long long monthlySpentCents
    ) const;

    // Works out the status of one budget for the amount spent this month.
    BudgetStatus getStatus(const Budget& budget, long long monthlySpentCents) const;

    // A short label for a status, such as "Over budget". The app shows this
    // text next to the colour so the status does not rely on colour alone.
    std::string getStatusLabel(BudgetStatus status) const;
};

#endif
