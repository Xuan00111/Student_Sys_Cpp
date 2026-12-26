#ifndef SCHOOL_STORAGE_H
#define SCHOOL_STORAGE_H

#include "models.h"

#include <filesystem>
#include <iosfwd>

namespace school {

// Replaces db after reading all three tables. An I/O error leaves db unchanged.
bool loadAll(Database& db, const std::filesystem::path& directory, std::ostream& diagnostics);
bool saveAll(const Database& db, const std::filesystem::path& directory, std::ostream& diagnostics);

} // namespace school

#endif // SCHOOL_STORAGE_H
