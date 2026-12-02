#include "AlertSystem.h"
#include "Validation.h"

std::string AlertSystem::checkBudget(
    const Budget& budget,
    long long monthlySpentCents
) const
{
    BudgetStatus status = getStatus(budget, monthlySpentCents);

    if (status == BudgetStatus::Exceeded)
    {
        long long overCents = -budget.getRemainingCents(monthlySpentCents);
        return "Budget alert: You are " + Validation::formatCents(overCents) +
               " over your " + budget.getCategory() + " budget this month.";
    }

    if (status == BudgetStatus::Reached)
    {
        return "Budget alert: You have reached your " +
               budget.getCategory() + " budget for this month.";
    }

    return "";
}

BudgetStatus AlertSystem::getStatus(const Budget& budget, long long monthlySpentCents) const
{
    long long limit = budget.getMonthlyLimitCents();

    if (monthlySpentCents > limit)
    {
        return BudgetStatus::Exceeded;
    }
    if (budget.hasReachedLimit(monthlySpentCents))
    {
        return BudgetStatus::Reached;
    }
    // Multiply instead of divide so the check stays in whole numbers.
    if (monthlySpentCents * 100 >= limit * nearLimitPercent)
    {
        return BudgetStatus::NearLimit;
    }
    return BudgetStatus::OnTrack;
}

std::string AlertSystem::getStatusLabel(BudgetStatus status) const
{
    switch (status)
    {
    case BudgetStatus::Exceeded:
        return "Over budget";
    case BudgetStatus::Reached:
        return "Limit reached";
    case BudgetStatus::NearLimit:
        return "Near limit";
    case BudgetStatus::OnTrack:
    default:
        return "On track";
    }
}
