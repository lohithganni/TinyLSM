#ifndef SSTABLE_H
#define SSTABLE_H

#include <fstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "Types.h"
#include "MemTable.h"
#include "Serializer.h"


template <typename K, typename V>
class SSTable
{
private:
    std::string path;

    explicit SSTable(const std::string& path)
        : path(path)
    {
    }

public:

    static SSTable<K, V> FromMemTable(
        const MemTable<K, V>& memtable,
        const std::string& path)
    {
        std::ofstream file(
            path,
            std::ios::binary
        );

        if (!file)
        {
            throw std::runtime_error(
                "Failed to create SSTable: " + path
            );
        }

        for (const auto& entry :
             memtable.GetData())
        {
            const K& key = entry.first;
            const V& value = entry.second;

            Serializer<K>::Write(
                file,
                key
            );

            Serializer<V>::Write(
                file,
                value
            );
        }

        if (!file)
        {
            throw std::runtime_error(
                "Failed while writing SSTable"
            );
        }

        file.close();

        return SSTable<K, V>(path);
    }


    static SSTable<K, V> OpenExisting(
        const std::string& path)
    {
        return SSTable<K, V>(path);
    }


    GetResult<V> Get(const K& key) const
    {
        std::ifstream file(
            path,
            std::ios::binary
        );

        if (!file)
        {
            throw std::runtime_error(
                "Failed to open SSTable: " + path
            );
        }

        while (true)
        {
            if (file.peek() ==
                std::char_traits<char>::eof())
            {
                break;
            }

            K keyInDB =
                Serializer<K>::Read(file);

            if (keyInDB > key)
            {
                return {
                    V{},
                    GetStatus::NOT_FOUND
                };
            }

            V value =
                Serializer<V>::Read(file);

            if (keyInDB == key)
            {
                if constexpr (
                    std::is_same<V, std::string>::value)
                {
                    if (value == TOMBSTONE)
                    {
                        return {
                            V{},
                            GetStatus::DELETED
                        };
                    }
                }

                return {
                    value,
                    GetStatus::FOUND
                };
            }
        }

        return {
            V{},
            GetStatus::NOT_FOUND
        };
    }


    const std::string& GetPath() const
    {
        return path;
    }
};

#endif