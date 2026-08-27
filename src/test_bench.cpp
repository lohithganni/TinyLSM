#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <cassert>

#include "DB.h"

namespace fs = std::filesystem;

/*
 * Simple test bench:
 *   1. Open a DB with a tiny MemTable limit.
 *   2. Insert enough keys to force multiple SSTable flushes.
 *   3. Verify SSTable files appear on disk.
 *   4. Read back keys to verify correctness across MemTable + SSTables.
 */

int main()
{
    const int MAX_MEMTABLE_SIZE = 5;   // tiny limit to trigger flushes quickly
    const int TOTAL_KEYS        = 23;  // > 4x the limit → at least 4 SSTables

    std::string db_dir = "./test_db_data";

    /* Clean up any leftover files from previous runs */
    if (fs::exists(db_dir))
        fs::remove_all(db_dir);
    fs::create_directory(db_dir);

    /* Change into the DB directory so SSTables land there */
    fs::current_path(db_dir);

    std::cout << "=== LSM-Tree SSTable Test Bench ===\n";
    std::cout << "MemTable limit : " << MAX_MEMTABLE_SIZE << " entries\n";
    std::cout << "Total keys     : " << TOTAL_KEYS << "\n\n";

    /* Phase 1: Open DB and insert keys */
    {
        DB<std::string, std::string> db(MAX_MEMTABLE_SIZE);

        for (int i = 0; i < TOTAL_KEYS; ++i)
        {
            std::string key   = "key_"   + std::to_string(i);
            std::string value = "value_" + std::to_string(i);
            db.Put(key, value);
            std::cout << "Put " << key << " => " << value << "\n";
        }

        std::cout << "\n--- Insert complete. ---\n\n";
    }
    /* DB destructor runs here; any remaining MemTable is NOT flushed in
       this minimal implementation, so the last few keys live only in WAL.
       That is expected behaviour for this toy engine. */

    /* Phase 2: Count SSTable files on disk */
    int sstable_count = 0;
    for (const auto& entry : fs::directory_iterator("."))
    {
        if (entry.is_regular_file())
        {
            std::string name = entry.path().filename().string();
            if (name.size() > 8 && name.substr(name.size() - 8) == ".sstable")
            {
                std::cout << "Found SSTable: " << name << "\n";
                ++sstable_count;
            }
        }
    }

    std::cout << "\nSSTable files created: " << sstable_count << "\n";

    int expected_sstables = TOTAL_KEYS / MAX_MEMTABLE_SIZE;
    std::cout << "Expected (minimum)  : " << expected_sstables << "\n";

    assert(sstable_count >= expected_sstables);
    std::cout << "\n[PASS] SSTable flush logic works.\n";

    /* Phase 3: Re-open DB and verify reads across MemTable + SSTables */
    {
        DB<std::string, std::string> db(MAX_MEMTABLE_SIZE);

        int found = 0, not_found = 0;
        for (int i = 0; i < TOTAL_KEYS; ++i)
        {
            std::string key = "key_" + std::to_string(i);
            auto result = db.Get(key);

            if (result.status == GetStatus::FOUND)
            {
                std::string expected = "value_" + std::to_string(i);
                assert(result.value == expected);
                ++found;
            }
            else
            {
                ++not_found;
            }
        }

        std::cout << "\nRead-back results:\n";
        std::cout << "  Found     : " << found << "\n";
        std::cout << "  Not found : " << not_found << "\n";

        /* Keys that were flushed to SSTable should be found.
           Keys still in WAL (last partial MemTable) are also found
           because WAL is replayed on open. */
        assert(found == TOTAL_KEYS);
        std::cout << "\n[PASS] All " << TOTAL_KEYS << " keys readable after restart.\n";
    }

    /* Phase 4: Test deletion + tombstone persistence */
    {
        DB<std::string, std::string> db(MAX_MEMTABLE_SIZE);

        db.Put("del_me", "original");
        db.Delete("del_me");

        auto res = db.Get("del_me");
        assert(res.status == GetStatus::DELETED);
        std::cout << "\n[PASS] Tombstone deletion works.\n";
    }

    /* Cleanup */
    fs::current_path("..");
    fs::remove_all(db_dir);

    std::cout << "\n=== All tests passed. ===\n";
    return 0;
}