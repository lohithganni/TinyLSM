#ifndef DB_H
#define DB_H

#include <string>
#include <vector>
#include <stdexcept>
#include <filesystem>

#include "MemTable.h"
#include "SSTable.h"

class DB
{
private:
    MemTable<std::string, std::string> memtable;
    std::vector<SSTable> sstables;
    int maxMemtableSize;
    int memtableSize;
    int sstableCounter;
    std::string walPath = "db.wal";
    
    void FlushMemTable()
    {
        std::string sstablePath =
            "data-" + std::to_string(sstableCounter) + ".sstable";

        SSTable sstable =
            SSTable::FromMemTable(
                memtable,
                sstablePath);

        sstables.push_back(std::move(sstable));

        sstableCounter++;

        // Create a fresh MemTable
        memtable = MemTable<std::string, std::string>();

        memtableSize = 0;
    }

public:
    DB(int maxMemtableSize)
        : maxMemtableSize(maxMemtableSize),
          memtableSize(0),
          sstableCounter(0)
    {
    }

    void Put(
        const std::string &key,
        const std::string &value)
    {
        memtable.Put(key, value);

        memtableSize++;

        if (memtableSize >= maxMemtableSize)
        {
            FlushMemTable();
        }
    }

    // Need to be corrected
    void LoadSSTables()
    {
        for (const auto &entry :
             std::filesystem::directory_iterator("data"))
        {

            if (!entry.is_regular_file())
                continue;

            std::string filename =
                entry.path().filename().string();

            // Look for data-N.sstable
            if (filename.rfind("data-", 0) != 0)
                continue;

            if (filename.size() <= 11)
                continue;

            std::string number =
                filename.substr(
                    5,
                    filename.size() - 5 - 8);

            int id = std::stoi(number);

            sstables.push_back(
                SSTable::OpenExisting(entry.path().string()));

            sstableCounter =
                std::max(sstableCounter, id + 1);
        }
    }
    GetResult Get(const std::string &key) const
    {

        // Check MemTable
        auto [value, found] = memtable.Get(key);

        if (found)
        {
            if (value == TOMBSTONE)
            {
                return {"", GetStatus::DELETED};
            }

            return {value, GetStatus::FOUND};
        }

        // Search newest → oldest
        for (auto it = sstables.rbegin();
             it != sstables.rend();
             ++it)
        {

            auto result = it->Get(key);

            if (result.status == GetStatus::FOUND)
            {
                return result;
            }

            if (result.status == GetStatus::DELETED)
            {
                return result;
            }

            // NOT_FOUND → continue
        }

        return {"", GetStatus::NOT_FOUND};
    }
};

#endif