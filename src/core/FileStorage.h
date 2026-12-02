#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

#include "BudgetManager.h"
#include <string>

// Saves Budgy's data to a file and loads it back into the manager.
class FileStorage
{
private:
    // Explains the most recent failure. "mutable" lets the const save and
    // load functions update it without changing anything else.
    mutable std::string lastError;

public:
    // Returns true if saving succeeds, otherwise false.
    bool saveToFile(
        const std::string& filename,
        const BudgetManager& manager
    ) const;

    // Returns true if loading succeeds, otherwise false.
    // The manager is only changed when the whole file is valid.
    bool loadFromFile(
        const std::string& filename,
        BudgetManager& manager
    ) const;

    // True if a file with this name exists (used to detect the first launch).
    bool fileExists(const std::string& filename) const;

    // A message describing why the last save or load failed.
    const std::string& getLastError() const;
};

#endif
