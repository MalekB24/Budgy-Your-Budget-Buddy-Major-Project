#include "BudgetManager.h"
#include "Budget.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include "AlertSystem.h"
#include "Transaction.h"
#include "FileStorage.h"
#include <vector>


void printMoney(long long cents)
{
    bool negative = cents < 0;

    if (negative)
    {
        cents = -cents;
    }

    std::cout << (negative ? "-$" : "$")
              << cents / 100 << "."
              << std::setw(2) << std::setfill('0') << cents % 100
              << std::setfill(' ');
}

int main()
{
    const std::string dataFile = "budgy_data.txt";

    BudgetManager manager(0);
    FileStorage fileStorage;

    char loadChoice;
    bool dataLoaded = false;

    std::cout << "Load saved Budgy data? (y/n): ";
    std::cin >> loadChoice;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (loadChoice == 'y' || loadChoice == 'Y')
    {
        dataLoaded = fileStorage.loadFromFile(dataFile, manager);

        if (dataLoaded)
        {
            std::cout << "Saved data loaded.\n";
        }
        else
        {
            std::cout << "Could not load saved data: "
                      << fileStorage.getLastError()
                      << "\nStarting a new budget.\n";
        }
    }

    if (!dataLoaded)
    {
        double startingBalanceDollars;

        std::cout << "Enter your starting balance in dollars: $";
        std::cin >> startingBalanceDollars;

        std::vector<Transaction> emptyTransactions;
        std::vector<Budget> emptyBudgets;

        manager.loadData(
            std::llround(startingBalanceDollars * 100),
            emptyTransactions,
            emptyBudgets
        );
    }

    int choice = 0;
    AlertSystem alertSystem;

    while (choice != 6)
    {
        std::cout << "\n1. Add income\n"
                  << "2. Add expense\n"
                  << "3. Show balance\n"
                  << "4. Set a category's monthly budget\n"
                  << "5. View category spending for a month\n"
                  << "6. Exit\n"
                  << "Choose an option: ";

        if (!(std::cin >> choice))
        {
            // Typing letters puts cin into a failed state; clear it so the
            // menu does not loop forever.
            if (std::cin.eof())
            {
                break;
            }
            std::cin.clear();
            choice = 0;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 1 || choice == 2)
        {
            double amountDollars;
            std::string description;
            std::string category;
            std::string date;

            std::cout << "Enter the amount in dollars: $";
            std::cin >> amountDollars;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            std::cout << "Enter a description: ";
            std::getline(std::cin, description);

            std::cout << "Enter a category: ";
            std::getline(std::cin, category);

            std::cout << "Enter the date (YYYY-MM-DD): ";
            std::getline(std::cin, date);

            TransactionType type =
                (choice == 1) ? TransactionType::Income : TransactionType::Expense;

            Transaction transaction(
                type,
                std::llround(amountDollars * 100),
                description,
                category,
                date
            );

            // addTransaction now checks the amount, text, and date.
            if (!manager.addTransaction(transaction))
            {
                std::cout << "Not saved: the amount must be more than $0, the "
                          << "description and category cannot be empty, and the "
                          << "date must be a real YYYY-MM-DD date.\n";
                continue;
            }

            if (type == TransactionType::Expense){
                std::string transactionMonth = date.substr(0, 7);

                for (const Budget& budget : manager.getBudgets())
                {
                    if (budget.getCategory() == category)
                    {
                        long long spentCents =
                            manager.calculateCategorySpendingCents(category, transactionMonth);

                        std::string alert = alertSystem.checkBudget(budget, spentCents);

                        if (!alert.empty())
                        {
                            std::cout << alert << '\n';
                        }

                        break;
                    }
                }
            }

            std::cout << "Updated balance: ";
            printMoney(manager.calculateCurrentBalance());
            std::cout << '\n';
        }
        else if (choice == 3)
        {
            std::cout << "Current balance: ";
            printMoney(manager.calculateCurrentBalance());
            std::cout << '\n';
        }
        else if (choice == 4)
        {
            std::string category;
            double limitDollars;

            std::cout << "Enter a category: ";
            std::getline(std::cin, category);

            std::cout << "Enter its monthly limit in dollars: $";
            std::cin >> limitDollars;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            Budget budget(category, std::llround(limitDollars * 100));

            // addBudget now updates an existing category instead of adding a duplicate.
            if (manager.addBudget(budget))
            {
                std::cout << "Monthly budget saved for " << category << ".\n";
            }
            else
            {
                std::cout << "Not saved: enter a category and a limit above $0.\n";
            }
        }
        else if (choice == 5)
        {
            std::string category;
            std::string month;
            bool foundBudget = false;

            std::cout << "Enter a category: ";
            std::getline(std::cin, category);

            std::cout << "Enter a month (YYYY-MM): ";
            std::getline(std::cin, month);

            for (const Budget& budget : manager.getBudgets())
            {
                if (budget.getCategory() == category)
                {
                    long long spentCents =
                        manager.calculateCategorySpendingCents(category, month);

                    std::cout << "\nBudget limit: ";
                    printMoney(budget.getMonthlyLimitCents());

                    std::cout << "\nSpent this month: ";
                    printMoney(spentCents);

                    std::cout << "\nRemaining: ";
                    printMoney(budget.getRemainingCents(spentCents));
                    std::cout<< '\n' ;

                    std::string alert = alertSystem.checkBudget(budget, spentCents);
                    if (!alert.empty())
                    {
                        std::cout << alert << '\n';
                    }

                    std::cout << '\n';
                    foundBudget = true;
                    break;
                }
            }

            if (!foundBudget)
            {
                std::cout << "No budget found for that category. Set one first.\n";
            }
        }
        else if (choice != 6)
        {
            std::cout << "Please choose an option from 1 to 6.\n";
        }
    }
    if (fileStorage.saveToFile(dataFile, manager))
    {
        std::cout << "Budgy data saved.\n";
    }
    else
    {
        std::cout << "Error: Budgy data could not be saved. "
                  << fileStorage.getLastError() << '\n';
    }
    return 0;
}