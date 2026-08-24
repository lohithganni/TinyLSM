#ifndef MEMTABLE_H
#define MEMTABLE_H

#include <map>
#include <utility>
#include <string>

const std::string TOMBSTONE = "__TOMBSTONE__";

template <typename K, typename V>
class MemTable {
    std::map<K, V> data;

public:

    void Put(const K& key, const V& value) {
        data[key] = value;
    }

    void Delete(const K& key) {
        data[key] = TOMBSTONE;
    }

    std::pair<V, bool> Get(const K& key) const {
        auto it = data.find(key);

        if (it == data.end()) {
            return {V{}, false};
        }

        return {it->second, true};
    }

    const std::map<K, V>& GetData() const {
        return data;
    }
};

#endif