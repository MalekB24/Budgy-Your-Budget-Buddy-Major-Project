#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

#include "BudgetManager.h"
#include <string>

// Saves Budgy's data to a file and loads it back into the manager.
class FileStorage
{
public:
    // Returns true if saving succeeds, otherwise false.
    bool saveToFile(
        const std::string& filename,
        const BudgetManager& manager
    ) const;

    // Returns true if loading succeeds, otherwise false.
    bool loadFromFile(
        const std::string& filename,
        BudgetManager& manager
    ) const;
};

#endif