#include "Validation.h"

#include <cctype>

namespace
{
    // True when every character from start to start + count is a digit.
    bool allDigits(const std::string& text, std::size_t start, std::size_t count)
    {
        for (std::size_t i = start; i < start + count; ++i)
        {
            if (!std::isdigit(static_cast<unsigned char>(text[i])))
            {
                return false;
            }
        }
        return true;
    }

    bool isLeapYear(int year)
    {
        return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    }

    int daysInMonth(int year, int month)
    {
        const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

        if (month == 2 && isLeapYear(year))
        {
            return 29;
        }
        return days[month - 1];
    }
}

namespace Validation
{
    bool isValidMonth(const std::string& month)
    {
        // Expected shape: YYYY-MM (7 characters).
        if (month.size() != 7 || month[4] != '-' ||
            !allDigits(month, 0, 4) || !allDigits(month, 5, 2))
        {
            return false;
        }

        int year = std::stoi(month.substr(0, 4));
        int monthNumber = std::stoi(month.substr(5, 2));
        return year >= 1900 && monthNumber >= 1 && monthNumber <= 12;
    }

    bool isValidDate(const std::string& date)
    {
        // Expected shape: YYYY-MM-DD (10 characters).
        if (date.size() != 10 || date[7] != '-' ||
            !isValidMonth(date.substr(0, 7)) || !allDigits(date, 8, 2))
        {
            return false;
        }

        int year = std::stoi(date.substr(0, 4));
        int month = std::stoi(date.substr(5, 2));
        int day = std::stoi(date.substr(8, 2));
        return day >= 1 && day <= daysInMonth(year, month);
    }

    std::string monthOf(const std::string& date)
    {
        return date.substr(0, 7);
    }

    std::string trim(const std::string& text)
    {
        std::size_t start = 0;
        std::size_t end = text.size();

        while (start < end && std::isspace(static_cast<unsigned char>(text[start])))
        {
            ++start;
        }
        while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])))
        {
            --end;
        }
        return text.substr(start, end - start);
    }

    bool parseDollarsToCents(const std::string& text,
                             long long& amountCents,
                             bool allowNegative)
    {
        std::string cleaned = trim(text);
        bool negative = false;

        if (!cleaned.empty() && cleaned[0] == '-')
        {
            negative = true;
            cleaned = cleaned.substr(1);
        }
        if (!cleaned.empty() && cleaned[0] == '$')
        {
            cleaned = cleaned.substr(1);
        }

        long long dollars = 0;
        long long cents = 0;
        int decimalDigits = 0;
        bool seenDigit = false;
        bool seenPoint = false;

        // Read one character at a time. Integer math avoids the rounding
        // problems that come with double (for example 0.1 + 0.2).
        for (char ch : cleaned)
        {
            if (ch == ',' && !seenPoint)
            {
                continue; // allow thousands separators like 1,200
            }
            if (ch == '.' && !seenPoint)
            {
                seenPoint = true;
                continue;
            }
            if (!std::isdigit(static_cast<unsigned char>(ch)))
            {
                return false;
            }

            seenDigit = true;
            int digit = ch - '0';

            if (seenPoint)
            {
                if (decimalDigits == 2)
                {
                    return false; // more than two decimal places
                }
                cents = cents * 10 + digit;
                ++decimalDigits;
            }
            else
            {
                if (dollars > 100000000000LL)
                {
                    return false; // unrealistically large; avoids overflow
                }
                dollars = dollars * 10 + digit;
            }
        }

        if (!seenDigit || (negative && !allowNegative))
        {
            return false;
        }
        if (decimalDigits == 1)
        {
            cents *= 10; // "4.5" means 4 dollars and 50 cents
        }

        amountCents = dollars * 100 + cents;
        if (negative)
        {
            amountCents = -amountCents;
        }
        return true;
    }

    std::string formatCents(long long cents)
    {
        bool negative = cents < 0;
        if (negative)
        {
            cents = -cents;
        }

        std::string dollars = std::to_string(cents / 100);

        // Insert a comma every three digits from the right.
        for (int i = static_cast<int>(dollars.size()) - 3; i > 0; i -= 3)
        {
            dollars.insert(static_cast<std::size_t>(i), ",");
        }

        long long remainder = cents % 100;
        std::string centText = (remainder < 10 ? "0" : "") + std::to_string(remainder);

        return (negative ? "-$" : "$") + dollars + "." + centText;
    }
}
