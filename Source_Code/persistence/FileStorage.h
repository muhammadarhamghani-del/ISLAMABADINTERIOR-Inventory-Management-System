#pragma once

#include <string>
#include "../datastructures/DynamicArray.h"
#include "../models/Models.h"

namespace i2 {

class InventorySystem;

/**
 * Permanent CSV-based file storage engine for ISLAMABADINTERIOR.
 * Saves and reloads all business entities safely with RFC-4180 style quoting.
 */
class FileStorage {
public:
    explicit FileStorage(const std::string& dataDir);

    void setDataDirectory(const std::string& dataDir);
    std::string dataDirectory() const { return m_dataDir; }

    bool saveAll(const InventorySystem& system, std::string& outError) const;
    bool loadAll(InventorySystem& system, std::string& outError) const;
    bool hasSavedData() const;

    static std::string escapeCsv(const std::string& field);
    static DynamicArray<std::string> parseCsvLine(const std::string& line);

private:
    std::string m_dataDir;
};

} // namespace i2
