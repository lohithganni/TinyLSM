#ifndef MEMTABLE_H
#define MEMTABLE_H

#include <map>
#include <string>
#include <fstream>
#include <cstdint>

#include "Types.h"

const char *TOMBSTONE = "__TOMBSTONE__";

template <typename K, typename V>
class MemTable
{
private:
    std::map<K, V> data;
    std::string wal_path_;
    std::ofstream wal_writer_;

    // Append a single key-value record to the WAL in a length-prefixed binary format.
    // Format: [key_size: 4 bytes][key_data][value_size: 4 bytes][value_data]
    void AppendToWAL(const K &key, const V &value)
    {
        uint32_t key_size = static_cast<uint32_t>(key.size());
        uint32_t value_size = static_cast<uint32_t>(value.size());

        wal_writer_.write(reinterpret_cast<const char *>(&key_size), sizeof(key_size));
        wal_writer_.write(key.data(), key_size);
        wal_writer_.write(reinterpret_cast<const char *>(&value_size), sizeof(value_size));
        wal_writer_.write(value.data(), value_size);
        wal_writer_.flush();
    }

    // Replay an existing WAL file into the in-memory map on startup.
    void ReplayWAL()
    {
        std::ifstream wal_reader(wal_path_, std::ios::binary);
        if (!wal_reader.is_open())
            return;

        while (wal_reader.peek() != EOF)
        {
            uint32_t key_size = 0, value_size = 0;

            wal_reader.read(reinterpret_cast<char *>(&key_size), sizeof(key_size));
            if (!wal_reader)
                break;

            K key(key_size, '\0');
            wal_reader.read(&key[0], key_size);

            wal_reader.read(reinterpret_cast<char *>(&value_size), sizeof(value_size));
            if (!wal_reader)
                break;

            V value(value_size, '\0');
            wal_reader.read(&value[0], value_size);

            data[std::move(key)] = std::move(value);
        }
    }

public:
    // wal_path: file used for durability. If it exists, we replay it.
    explicit MemTable(const std::string &wal_path = "db.wal")
        : wal_path_(wal_path)
    {
        // 1. Recover state from previous run if WAL exists
        ReplayWAL();

        // 2. Open WAL in append + binary mode for new writes
        wal_writer_.open(wal_path_, std::ios::app | std::ios::binary);
    }

    // Insert or overwrite a key. WAL is written before the in-memory map is updated.
    void Put(const K &key, const V &value)
    {
        AppendToWAL(key, value);
        data[key] = value;
    }

    // In an LSM tree, an update is semantically identical to a Put (new version).
    void Update(const K &key, const V &value)
    {
        Put(key, value);
    }

    // Delete writes a tombstone marker to the WAL and memory.
    void Delete(const K &key)
    {
        V tombstone(TOMBSTONE);
        AppendToWAL(key, tombstone);
        data[key] = tombstone;
    }

    GetResult<V> Get(const K &key) const
    {
        auto it = data.find(key);

        if (it == data.end())
        {
            return {V{}, GetStatus::NOT_FOUND};
        }

        // Explicit string comparison instead of pointer comparison
        if (it->second == V(TOMBSTONE))
        {
            return {V{}, GetStatus::DELETED};
        }

        return {it->second, GetStatus::FOUND};
    }

    const std::map<K, V> &GetData() const
    {
        return data;
    }
};

#endif