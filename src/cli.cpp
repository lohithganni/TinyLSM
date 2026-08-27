#include "CLI11.hpp"  // single header from github.com/CLIUtils/CLI11
#include "DB.h"
#include <iostream>

int main(int argc, char** argv) {
    CLI::App app{"LSM-Tree Storage Engine"};

    std::string db_path = "data/";
    app.add_option("-p,--path", db_path, "Database directory");

    // PUT
    auto put = app.add_subcommand("put", "Insert a key-value pair");
    std::string put_key, put_value;
    put->add_option("key", put_key)->required();
    put->add_option("value", put_value)->required();
    put->callback([&]() {
        DB<std::string, std::string> db(maxMemTableSize, db_path);
        db.Put(put_key, put_value);
        std::cout << "OK\n";
    });

    // GET
    auto get = app.add_subcommand("get", "Retrieve a value");
    std::string get_key;
    get->add_option("key", get_key)->required();
    get->callback([&]() {
        DB<std::string, std::string> db(maxMemTableSize, db_path);
        auto result = db.Get(get_key);
        if (result.status == GetStatus::FOUND)
            std::cout << result.value << "\n";
        else
            std::cout << "(nil)\n";
    });

    // COMPACT
    auto compact = app.add_subcommand("compact", "Trigger SSTable compaction");
    compact->callback([&]() {
        DB<std::string, std::string> db(maxMemTableSize, db_path);
        db.Compact();
        std::cout << "Compaction complete.\n";
    });

    CLI11_PARSE(app, argc, argv);
}