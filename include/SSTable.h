#ifndef SSTABLE_H
#define SSTABLE_H

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

#include "MemTable.h"

enum class GetStatus
{
    FOUND,
    NOT_FOUND,
    DELETED
};

struct GetResult
{
    std::string value;
    GetStatus status;
};

class SSTable
{
private:
    std::string path;

    // Private constructor.
    // SSTables are created through the factory method.
    explicit SSTable(const std::string &path)
        : path(path) {}

public:
    /*
     * Factory method.
     *
     * Takes a MemTable, writes it to disk,
     * and returns the resulting SSTable object.
     */
    static SSTable FromMemTable(
        const MemTable<std::string, std::string> &memtable,
        const std::string &path)
    {
        std::ofstream file(path, std::ios::binary);

        if (!file)
        {
            throw std::runtime_error(
                "Failed to create SSTable: " + path);
        }

        /*
         * std::map keeps entries sorted by key.
         */
        for (const auto &entry : memtable.GetData())
        {

            const std::string &key = entry.first;
            const std::string &value = entry.second;

            uint64_t keySize = key.size();
            uint64_t valueSize = value.size();

            // Write key size
            file.write(
                reinterpret_cast<const char *>(&keySize),
                sizeof(keySize));

            // Write key
            file.write(
                key.data(),
                keySize);

            // Write value size
            file.write(
                reinterpret_cast<const char *>(&valueSize),
                sizeof(valueSize));

            // Write value
            file.write(
                value.data(),
                valueSize);

            if (!file)
            {
                throw std::runtime_error(
                    "Failed while writing SSTable");
            }
        }

        file.close();

        return SSTable(path);
    }

    static SSTable OpenExisting(const std::string &path)
    {
        return SSTable(path);
    }

    /*
     * Search this SSTable for a key.
     *
     * Returns:
     *
     * {value, FOUND}
     *     Key exists with a normal value.
     *
     * {"", DELETED}
     *     Key exists but contains a tombstone.
     *
     * {"", NOT_FOUND}
     *     Key does not exist in this SSTable.
     */
    GetResult Get(const std::string &key) const
    {

        std::ifstream file(path, std::ios::binary);

        if (!file)
        {
            throw std::runtime_error(
                "Failed to open SSTable: " + path);
        }

        while (true)
        {

            uint64_t keySize;

            // Read key size
            file.read(
                reinterpret_cast<char *>(&keySize),
                sizeof(keySize));

            // Normal end of file
            if (file.eof())
            {
                break;
            }

            if (!file)
            {
                throw std::runtime_error(
                    "Failed to read key size");
            }

            // Read key
            std::string keyInDB(keySize, '\0');

            file.read(
                keyInDB.data(),
                keySize);

            if (!file)
            {
                throw std::runtime_error(
                    "Failed to read key");
            }

            /*
             * SSTable is sorted.
             *
             * If the current key is greater than the
             * requested key, the requested key cannot
             * appear later.
             */
            if (keyInDB > key)
            {
                return {"", GetStatus::NOT_FOUND};
            }

            uint64_t valueSize;

            // Read value size
            file.read(
                reinterpret_cast<char *>(&valueSize),
                sizeof(valueSize));

            if (!file)
            {
                throw std::runtime_error(
                    "Failed to read value size");
            }

            // Read value
            std::string value(valueSize, '\0');

            file.read(
                value.data(),
                valueSize);

            if (!file)
            {
                throw std::runtime_error(
                    "Failed to read value");
            }

            // Key found
            if (keyInDB == key)
            {

                if (value == TOMBSTONE)
                {
                    return {"", GetStatus::DELETED};
                }

                return {value, GetStatus::FOUND};
            }
        }

        return {"", GetStatus::NOT_FOUND};
    }

    /*
     * Returns the location of this SSTable.
     */
    const std::string &GetPath() const
    {
        return path;
    }
};

#endif