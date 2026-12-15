// BudgyWeb.cpp
//
// The bridge between the web app (React, in web/) and the Budgy C++ core.
// Emscripten compiles this file together with src/core/*.cpp into
// WebAssembly (budgy_core.wasm), which runs inside the browser.
//
// The web page never calculates money itself. It calls the functions
// below, and they use the real classes: BudgetManager for balances and
// spending, AlertSystem for budget warnings, FileStorage for the save
// file, SixMonthProjection for the six-month estimate, and Validation for
// checking input.
//
// Results are returned as JSON text, which JavaScript turns into objects
// with JSON.parse(). Money is passed as whole cents and as formatted text
// ("$1,234.56"), so the page never does floating-point money math.
//
// "embind" (the EMSCRIPTEN_BINDINGS block at the bottom) is Emscripten's
// tool for making C++ classes callable from JavaScript.

#include "AlertSystem.h"
#include "Budget.h"
#include "BudgetManager.h"
#include "FileStorage.h"
#include "SixMonthProjection.h"
#include "Transaction.h"
#include "Validation.h"

#include <emscripten/bind.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    // In the browser, FileStorage reads and writes this file in Emscripten's
    // in-memory file system. JavaScript then copies the text to IndexedDB.
    const std::string saveFilePath = "/budgy_data.txt";

    // Turns text into a JSON string literal, escaping special characters.
    std::string jsonString(const std::string& text)
    {
        std::string result = "\"";
        for (char ch : text)
        {
            switch (ch)
            {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20)
                {
                    result += ' ';
                }
                else
                {
                    result += ch;
                }
            }
        }
        return result + "\"";
    }

    std::string jsonBool(bool value)
    {
        return value ? "true" : "false";
    }

    // A dollar amount as both cents and display text, e.g.
    // {"cents":1250,"text":"$12.50"}
    std::string jsonMoney(long long cents)
    {
        return "{\"cents\":" + std::to_string(cents) +
               ",\"text\":" + jsonString(Validation::formatCents(cents)) + "}";
    }

    std::string statusKey(BudgetStatus status)
    {
        switch (status)
        {
        case BudgetStatus::Exceeded:  return "exceeded";
        case BudgetStatus::Reached:   return "reached";
        case BudgetStatus::NearLimit: return "near";
        case BudgetStatus::OnTrack:
        default:                      return "ontrack";
        }
    }

    // Plain number text for an edit box, e.g. 125000 -> "1250.00".
    std::string centsToInput(long long cents)
    {
        std::string sign = cents < 0 ? "-" : "";
        long long positive = cents < 0 ? -cents : cents;
        std::string centText = std::to_string(positive % 100);
        if (centText.size() < 2)
        {
            centText = "0" + centText;
        }
        return sign + std::to_string(positive / 100) + "." + centText;
    }

    const std::vector<std::string> defaultCategories = {
        "Food", "Groceries", "Transportation", "Housing", "Bills",
        "Entertainment", "Shopping", "Health", "Education", "Salary", "Other"
    };
}

class BudgyWebEngine
{
private:
    BudgetManager manager;
    AlertSystem alertSystem;
    FileStorage fileStorage;

    std::string budgetJson(const Budget& budget, const std::string& month) const
    {
        long long spent = manager.calculateCategorySpendingCents(budget.getCategory(), month);
        long long remaining = budget.getRemainingCents(spent);
        BudgetStatus status = alertSystem.getStatus(budget, spent);
        long long percent = spent * 100 / budget.getMonthlyLimitCents();

        std::ostringstream out;
        out << "{\"category\":" << jsonString(budget.getCategory())
            << ",\"limit\":" << jsonMoney(budget.getMonthlyLimitCents())
            << ",\"limitInput\":" << jsonString(centsToInput(budget.getMonthlyLimitCents()))
            << ",\"spent\":" << jsonMoney(spent)
            << ",\"remaining\":" << jsonMoney(remaining)
            << ",\"over\":" << jsonMoney(remaining < 0 ? -remaining : 0)
            << ",\"percent\":" << percent
            << ",\"status\":" << jsonString(statusKey(status))
            << ",\"statusLabel\":" << jsonString(alertSystem.getStatusLabel(status))
            << ",\"isAlert\":" << jsonBool(status == BudgetStatus::Reached ||
                                           status == BudgetStatus::Exceeded)
            << ",\"alertMessage\":" << jsonString(alertSystem.checkBudget(budget, spent))
            << "}";
        return out.str();
    }

    std::string transactionJson(const Transaction& transaction, std::size_t index) const
    {
        bool isIncome = transaction.getType() == TransactionType::Income;
        std::ostringstream out;
        out << "{\"index\":" << index
            << ",\"type\":" << jsonString(isIncome ? "income" : "expense")
            << ",\"amount\":" << jsonMoney(transaction.getAmountCents())
            << ",\"description\":" << jsonString(transaction.getDescription())
            << ",\"category\":" << jsonString(transaction.getCategory())
            << ",\"date\":" << jsonString(transaction.getDate())
            << "}";
        return out.str();
    }

public:
    BudgyWebEngine()
        : manager(0)
    {
    }

    // ----- Saving and loading (through FileStorage) -----

    // Loads saved text (from IndexedDB). Returns "" on success, or the
    // reason the data was rejected. On failure nothing is changed.
    std::string loadSavedText(const std::string& text)
    {
        {
            std::ofstream file(saveFilePath);
            file << text;
        }
        if (!fileStorage.loadFromFile(saveFilePath, manager))
        {
            return fileStorage.getLastError();
        }
        return "";
    }

    // Produces the save-file text for IndexedDB using FileStorage.
    // Returns "" if saving failed (see lastStorageError()).
    std::string savedText()
    {
        if (!fileStorage.saveToFile(saveFilePath, manager))
        {
            return "";
        }
        std::ifstream file(saveFilePath);
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    // Checks that save text would load correctly, without changing anything.
    // The app uses this before writing to IndexedDB so it never stores
    // incomplete or invalid data over a good save.
    std::string checkSavedText(const std::string& text) const
    {
        const std::string checkPath = "/budgy_check.txt";
        {
            std::ofstream file(checkPath);
            file << text;
        }
        BudgetManager scratch(0);
        FileStorage checker;
        if (!checker.loadFromFile(checkPath, scratch))
        {
            return checker.getLastError();
        }
        return "";
    }

    std::string lastStorageError() const
    {
        return fileStorage.getLastError();
    }

    // ----- Actions. Each returns "" on success or a message for the user. -----

    std::string startFresh(const std::string& balanceText)
    {
        long long cents = 0;
        std::string trimmed = Validation::trim(balanceText);
        if (!trimmed.empty() && !Validation::parseDollarsToCents(trimmed, cents, true))
        {
            return "Enter your balance as a number, for example 1250 or 1250.75.";
        }
        manager.clearAllData();
        manager.setStartingBalanceCents(cents);
        return "";
    }

    std::string setStartingBalance(const std::string& balanceText)
    {
        long long cents = 0;
        if (!Validation::parseDollarsToCents(balanceText, cents, true))
        {
            return "Enter the balance as a number, for example 1250 or -40.50.";
        }
        manager.setStartingBalanceCents(cents);
        return "";
    }

    // Returns JSON: {"error": "...", "alert": null | {title, message, status}}
    std::string addTransaction(bool isIncome,
                               const std::string& amountText,
                               const std::string& description,
                               const std::string& category,
                               const std::string& date)
    {
        auto failure = [](const std::string& message) {
            return "{\"error\":" + jsonString(message) + ",\"field\":\"\",\"alert\":null}";
        };
        auto fieldFailure = [](const std::string& field, const std::string& message) {
            return "{\"error\":" + jsonString(message) + ",\"field\":" + jsonString(field) +
                   ",\"alert\":null}";
        };

        long long cents = 0;
        if (Validation::trim(amountText).empty())
        {
            return fieldFailure("amount", "Enter an amount.");
        }
        if (!Validation::parseDollarsToCents(amountText, cents))
        {
            return fieldFailure("amount",
                "Enter a positive amount like 12.50 (numbers only, up to two decimal places).");
        }
        if (cents <= 0)
        {
            return fieldFailure("amount", "The amount must be more than $0.00.");
        }
        if (Validation::trim(description).empty())
        {
            return fieldFailure("description", "Enter a short description, such as \"Lunch\".");
        }
        if (Validation::trim(category).empty())
        {
            return fieldFailure("category", "Choose or type a category.");
        }
        if (!Validation::isValidDate(Validation::trim(date)))
        {
            return fieldFailure("date", "Enter a real date in the form YYYY-MM-DD.");
        }

        // Reuse the spelling of an existing budget's category ("food" -> "Food")
        // so the history looks consistent. Matching is case-insensitive anyway.
        std::string categoryName = Validation::trim(category);
        const Budget* existing = manager.findBudget(categoryName);
        if (existing != nullptr)
        {
            categoryName = existing->getCategory();
        }

        Transaction transaction(isIncome ? TransactionType::Income : TransactionType::Expense,
                                cents,
                                Validation::trim(description),
                                categoryName,
                                Validation::trim(date));

        if (!manager.addTransaction(transaction))
        {
            return failure("This transaction is not valid.");
        }

        // After an expense, ask AlertSystem about that category's budget for
        // the month of the transaction's date.
        std::string alert = "null";
        if (!isIncome)
        {
            const Budget* budget = manager.findBudget(transaction.getCategory());
            if (budget != nullptr)
            {
                std::string month = Validation::monthOf(transaction.getDate());
                long long spent = manager.calculateCategorySpendingCents(budget->getCategory(), month);
                std::string message = alertSystem.checkBudget(*budget, spent);
                if (!message.empty())
                {
                    BudgetStatus status = alertSystem.getStatus(*budget, spent);
                    alert = "{\"title\":" +
                            jsonString(alertSystem.getStatusLabel(status) + ": " + budget->getCategory()) +
                            ",\"message\":" + jsonString(message) +
                            ",\"status\":" + jsonString(statusKey(status)) + "}";
                }
            }
        }

        return "{\"error\":\"\",\"field\":\"\",\"alert\":" + alert + "}";
    }

    bool removeTransaction(int index)
    {
        return index >= 0 && manager.removeTransaction(static_cast<std::size_t>(index));
    }

    std::string setBudget(const std::string& category, const std::string& limitText)
    {
        if (Validation::trim(category).empty())
        {
            return "Choose or type a category.";
        }
        long long cents = 0;
        if (!Validation::parseDollarsToCents(limitText, cents) || cents <= 0)
        {
            return "Enter a monthly limit above $0.00, like 200 or 150.50.";
        }
        if (!manager.addBudget(Budget(Validation::trim(category), cents)))
        {
            return "This budget is not valid.";
        }
        return "";
    }

    // ----- Six-month projection (estimates only) -----

    // Takes the expected monthly income and expenses the user typed, checks
    // them, and asks SixMonthProjection for six month-end balances starting
    // from BudgetManager::calculateCurrentBalance(). Nothing is saved.
    // Returns JSON: {"error", "field", "isEstimate", "currentBalance",
    // "monthlyIncome", "monthlyExpenses", "monthlyChange", "balances": [...]}
    std::string getSixMonthProjection(const std::string& incomeText,
                                      const std::string& expenseText) const
    {
        auto fieldFailure = [](const std::string& field, const std::string& message) {
            return "{\"error\":" + jsonString(message) + ",\"field\":" + jsonString(field) +
                   ",\"isEstimate\":true,\"balances\":[]}";
        };

        long long incomeCents = 0;
        long long expenseCents = 0;
        if (Validation::trim(incomeText).empty())
        {
            return fieldFailure("income", "Enter your expected monthly income (0 if none).");
        }
        if (!Validation::parseDollarsToCents(incomeText, incomeCents))
        {
            return fieldFailure("income",
                "Enter income as a positive number like 2500 or 2500.50 (up to two decimal places).");
        }
        if (Validation::trim(expenseText).empty())
        {
            return fieldFailure("expenses", "Enter your expected monthly expenses (0 if none).");
        }
        if (!Validation::parseDollarsToCents(expenseText, expenseCents))
        {
            return fieldFailure("expenses",
                "Enter expenses as a positive number like 1800 or 1800.25 (up to two decimal places).");
        }

        long long currentBalance = manager.calculateCurrentBalance();
        SixMonthProjection projection(currentBalance, incomeCents, expenseCents);
        std::vector<long long> balances = projection.calculateProjectedBalances();

        std::ostringstream out;
        out << "{\"error\":\"\",\"field\":\"\",\"isEstimate\":true"
            << ",\"currentBalance\":" << jsonMoney(currentBalance)
            << ",\"monthlyIncome\":" << jsonMoney(incomeCents)
            << ",\"monthlyExpenses\":" << jsonMoney(expenseCents)
            << ",\"monthlyChange\":" << jsonMoney(incomeCents - expenseCents)
            << ",\"balances\":[";
        for (std::size_t i = 0; i < balances.size(); ++i)
        {
            out << (i ? "," : "") << jsonMoney(balances[i]);
        }
        out << "]}";
        return out.str();
    }

    bool removeBudget(const std::string& category)
    {
        return manager.removeBudget(category);
    }

    void reset()
    {
        manager.clearAllData();
    }

    // ----- Read-only views, as JSON -----

    // Everything the Dashboard, Budgets, and Settings screens show for one
    // month (YYYY-MM).
    std::string summaryJson(const std::string& month) const
    {
        long long budgetLimitTotal = 0;
        long long budgetSpentTotal = 0;
        int alertCount = 0;

        std::ostringstream budgets;
        bool first = true;
        for (const Budget& budget : manager.getBudgets())
        {
            long long spent = manager.calculateCategorySpendingCents(budget.getCategory(), month);
            budgetLimitTotal += budget.getMonthlyLimitCents();
            budgetSpentTotal += spent;
            if (budget.hasReachedLimit(spent))
            {
                ++alertCount;
            }
            budgets << (first ? "" : ",") << budgetJson(budget, month);
            first = false;
        }

        long long income = manager.calculateMonthlyIncomeCents(month);
        long long expenses = manager.calculateMonthlyExpenseCents(month);

        std::ostringstream out;
        out << "{\"month\":" << jsonString(month)
            << ",\"balance\":" << jsonMoney(manager.calculateCurrentBalance())
            << ",\"startingBalance\":" << jsonMoney(manager.getStartingBalanceCents())
            << ",\"startingBalanceInput\":" << jsonString(centsToInput(manager.getStartingBalanceCents()))
            << ",\"transactionCount\":" << manager.getTransactions().size()
            << ",\"income\":" << jsonMoney(income)
            << ",\"expenses\":" << jsonMoney(expenses)
            << ",\"net\":" << jsonMoney(income - expenses)
            << ",\"budgetLimitTotal\":" << jsonMoney(budgetLimitTotal)
            << ",\"budgetSpentTotal\":" << jsonMoney(budgetSpentTotal)
            << ",\"budgetRemainingTotal\":" << jsonMoney(budgetLimitTotal - budgetSpentTotal)
            << ",\"alertCount\":" << alertCount
            << ",\"budgets\":[" << budgets.str() << "]"
            << ",\"categories\":" << categoriesJson()
            << "}";
        return out.str();
    }

    // Transactions newest first. month ("" = all), category ("" = all),
    // type ("all", "income", "expense").
    std::string transactionsJson(const std::string& month,
                                 const std::string& category,
                                 const std::string& type) const
    {
        const std::vector<Transaction>& all = manager.getTransactions();

        // Positions newest entry first, then sorted by date (newest first).
        std::vector<std::size_t> order;
        for (std::size_t i = all.size(); i > 0; --i)
        {
            order.push_back(i - 1);
        }
        std::stable_sort(order.begin(), order.end(), [&all](std::size_t a, std::size_t b) {
            return all[a].getDate() > all[b].getDate();
        });

        long long incomeTotal = 0;
        long long expenseTotal = 0;
        std::ostringstream items;
        bool first = true;

        for (std::size_t index : order)
        {
            const Transaction& transaction = all[index];
            bool isIncome = transaction.getType() == TransactionType::Income;

            if (!month.empty() && Validation::monthOf(transaction.getDate()) != month) continue;
            if (!category.empty() && !BudgetManager::sameCategory(transaction.getCategory(), category)) continue;
            if (type == "income" && !isIncome) continue;
            if (type == "expense" && isIncome) continue;

            (isIncome ? incomeTotal : expenseTotal) += transaction.getAmountCents();
            items << (first ? "" : ",") << transactionJson(transaction, index);
            first = false;
        }

        return "{\"items\":[" + items.str() + "],\"income\":" + jsonMoney(incomeTotal) +
               ",\"expenses\":" + jsonMoney(expenseTotal) + "}";
    }

    // Months (YYYY-MM) that have at least one transaction, newest first.
    std::string monthsJson() const
    {
        std::vector<std::string> months;
        for (const Transaction& transaction : manager.getTransactions())
        {
            std::string month = Validation::monthOf(transaction.getDate());
            if (std::find(months.begin(), months.end(), month) == months.end())
            {
                months.push_back(month);
            }
        }
        std::sort(months.rbegin(), months.rend());

        std::string result = "[";
        for (std::size_t i = 0; i < months.size(); ++i)
        {
            result += (i ? "," : "") + jsonString(months[i]);
        }
        return result + "]";
    }

    // Starter categories plus any the user typed, without duplicates.
    std::string categoriesJson() const
    {
        std::vector<std::string> names = defaultCategories;
        auto addIfNew = [&names](const std::string& name) {
            for (const std::string& existing : names)
            {
                if (BudgetManager::sameCategory(existing, name)) return;
            }
            names.push_back(name);
        };
        for (const Budget& budget : manager.getBudgets()) addIfNew(budget.getCategory());
        for (const Transaction& transaction : manager.getTransactions()) addIfNew(transaction.getCategory());

        std::string result = "[";
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            result += (i ? "," : "") + jsonString(names[i]);
        }
        return result + "]";
    }

    bool isValidDate(const std::string& date) const
    {
        return Validation::isValidDate(date);
    }

    std::string formatCents(double cents) const
    {
        return Validation::formatCents(static_cast<long long>(cents));
    }
};

EMSCRIPTEN_BINDINGS(budgy_core)
{
    emscripten::class_<BudgyWebEngine>("BudgyWebEngine")
        .constructor<>()
        .function("loadSavedText", &BudgyWebEngine::loadSavedText)
        .function("savedText", &BudgyWebEngine::savedText)
        .function("checkSavedText", &BudgyWebEngine::checkSavedText)
        .function("lastStorageError", &BudgyWebEngine::lastStorageError)
        .function("startFresh", &BudgyWebEngine::startFresh)
        .function("setStartingBalance", &BudgyWebEngine::setStartingBalance)
        .function("addTransaction", &BudgyWebEngine::addTransaction)
        .function("removeTransaction", &BudgyWebEngine::removeTransaction)
        .function("setBudget", &BudgyWebEngine::setBudget)
        .function("removeBudget", &BudgyWebEngine::removeBudget)
        .function("getSixMonthProjection", &BudgyWebEngine::getSixMonthProjection)
        .function("reset", &BudgyWebEngine::reset)
        .function("summaryJson", &BudgyWebEngine::summaryJson)
        .function("transactionsJson", &BudgyWebEngine::transactionsJson)
        .function("monthsJson", &BudgyWebEngine::monthsJson)
        .function("categoriesJson", &BudgyWebEngine::categoriesJson)
        .function("isValidDate", &BudgyWebEngine::isValidDate)
        .function("formatCents", &BudgyWebEngine::formatCents);
}
