#ifndef DB_H
#define DB_H

#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <utility>
#include <fstream>

#include "MemTable.h"
#include "SSTable.h"

template <typename K, typename V>
class DB
{
private:
    /* WAL path is declared first so it is initialized before MemTable */
    std::string walPath = "db.wal";

    MemTable<K, V> memtable;
    std::vector<SSTable<K, V>> sstables;

    int maxMemtableSize;
    int memtableSize;
    int sstableCounter;


    void FlushMemTable()
    {
        std::string sstablePath =
            "data-" +
            std::to_string(sstableCounter) +
            ".sstable";

        SSTable<K, V> sstable =
            SSTable<K, V>::FromMemTable(
                memtable,
                sstablePath
            );

        sstables.push_back(
            std::move(sstable)
        );

        sstableCounter++;

        /*
         * WAL entries are now persisted in the SSTable.
         * Destroy the old MemTable (closes its WAL handle),
         * truncate the WAL file to 0 bytes, then start a
         * fresh MemTable with an empty WAL.
         */
        memtable = MemTable<K, V>();               // closes old WAL handle
        std::ofstream(walPath,
                       std::ios::out |
                       std::ios::trunc).close();  // zero-out WAL file

        memtable = MemTable<K, V>(walPath);        // starts clean
        memtableSize = 0;
    }


    void LoadSSTables()
    {
        std::vector<std::pair<int, std::string>> files;

        for (const auto& entry :
             std::filesystem::directory_iterator("."))
        {
            if (!entry.is_regular_file())
                continue;

            std::string filename =
                entry.path().filename().string();

            if (filename.rfind("data-", 0) != 0)
                continue;

            if (filename.size() <= 13)
                continue;

            if (filename.substr(filename.size() - 8) != ".sstable")
                continue;

            std::string number =
                filename.substr(
                    5,
                    filename.size() - 5 - 8
                );

            try
            {
                int id = std::stoi(number);
                files.push_back({id, entry.path().string()});
            }
            catch (...)
            {
                continue;
            }
        }

        std::sort(
            files.begin(),
            files.end(),
            [](const auto& a, const auto& b)
            {
                return a.first < b.first;
            }
        );

        for (const auto& file : files)
        {
            sstables.push_back(
                SSTable<K, V>::OpenExisting(file.second)
            );

            sstableCounter =
                std::max(
                    sstableCounter,
                    file.first + 1
                );
        }
    }


public:

    explicit DB(int maxMemtableSize)
        : maxMemtableSize(maxMemtableSize),
          memtable(walPath),   // pass WAL path to MemTable
          memtableSize(0),
          sstableCounter(0)
    {
        LoadSSTables();
    }


    void Put(
        const K& key,
        const V& value
    )
    {
        memtable.Put(key, value);
        memtableSize++;

        if (memtableSize >= maxMemtableSize)
        {
            FlushMemTable();
        }
    }


    void Delete(const K& key)
    {
        memtable.Delete(key);
        memtableSize++;

        if (memtableSize >= maxMemtableSize)
        {
            FlushMemTable();
        }
    }


    GetResult<V> Get(const K& key) const
    {
        GetResult<V> result = memtable.Get(key);

        if (result.status != GetStatus::NOT_FOUND)
        {
            return result;
        }

        for (auto it = sstables.rbegin();
             it != sstables.rend();
             ++it)
        {
            result = it->Get(key);

            if (result.status != GetStatus::NOT_FOUND)
            {
                return result;
            }
        }

        return {
            V{},
            GetStatus::NOT_FOUND
        };
    }
};

#endif