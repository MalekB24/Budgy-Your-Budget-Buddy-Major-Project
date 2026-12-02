#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

// Small helper functions that check user input before it reaches the
// Budgy classes. They are plain functions (not a class) because they do
// not need to remember anything between calls.
namespace Validation
{
    // True for a real calendar date written as YYYY-MM-DD, such as 2026-02-28.
    // Leap years are handled, so 2024-02-29 is valid but 2026-02-29 is not.
    bool isValidDate(const std::string& date);

    // True for a month written as YYYY-MM, such as 2026-12.
    bool isValidMonth(const std::string& month);

    // Returns the YYYY-MM part of a YYYY-MM-DD date.
    std::string monthOf(const std::string& date);

    // Converts text such as "12.50", "$1,200" or "7" into cents.
    // Returns true and fills amountCents if the text is a valid amount
    // with at most two decimal places. Negative amounts are allowed only
    // when allowNegative is true (used for a starting balance).
    bool parseDollarsToCents(const std::string& text,
                             long long& amountCents,
                             bool allowNegative = false);

    // Formats cents as dollars, such as 123456 -> "$1,234.56" and -500 -> "-$5.00".
    std::string formatCents(long long cents);

    // Removes spaces from the start and end of a piece of text.
    std::string trim(const std::string& text);
}

#endif
