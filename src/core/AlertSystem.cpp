#include "AlertSystem.h"

std::string AlertSystem::checkBudget(
    const Budget& budget,
    long long monthlySpentCents
) const
{
    if (budget.hasReachedLimit(monthlySpentCents))
    {
        return "Budget alert: You have reached or exceeded your " +
               budget.getCategory() + " budget.";
    }

    return "";
}