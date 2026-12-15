#ifndef SIX_MONTH_PROJECTION_H
#define SIX_MONTH_PROJECTION_H

#include <vector>

// Estimates the balance at the end of each of the next six months.
// It starts from the current balance (from BudgetManager) and assumes the
// user's expected monthly income and expenses stay the same every month.
// The results are estimates, not predictions: real spending will differ.
// All amounts are whole cents, so no floating-point money math is used.
class SixMonthProjection
{
private:
    long long currentBalanceCents;
    long long expectedMonthlyIncomeCents;
    long long expectedMonthlyExpenseCents;

public:
    // Number of months the projection covers.
    static const int monthCount = 6;

    // Stores the starting point and the user's expected monthly amounts.
    SixMonthProjection(long long currentBalanceCents,
                       long long expectedMonthlyIncomeCents,
                       long long expectedMonthlyExpenseCents);

    // Returns six month-end balances in cents. Month 1 is the current balance
    // plus one month of income minus one month of expenses; each later month
    // builds on the month before. Balances can go below zero.
    std::vector<long long> calculateProjectedBalances() const;
};

#endif
