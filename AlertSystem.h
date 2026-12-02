#ifndef ALERT_SYSTEM_H
#define ALERT_SYSTEM_H

#include "Budget.h"
#include <string>

// Creates a warning message when spending reaches a budget limit.
class AlertSystem
{
public:
    // Returns an alert message, or an empty string if the limit has not been reached.
    std::string checkBudget(
        const Budget& budget,
        long long monthlySpentCents
    ) const;
};

#endif