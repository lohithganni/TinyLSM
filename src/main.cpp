#include <iostream>
#include <string>
#include "DB.h"
#include "Types.h"
const int maxMemTableSize = 1000;

int main() {
    DB<std::string,std::string> db(maxMemTableSize);
    std::string command;
    std::cout << "Enter command (type 'help' for list of commands): ";
    while (std::cin >> command) {
        if (command == "put") {
            std::string key, value;
            std::cout << "key: ";
            std::cin >> key;
            std::cout << "value: ";
            std::cin >> value;
            db.Put(key, value);
            std::cout << "Inserted." << std::endl;
        } else if (command == "get") {
            std::string key;
            std::cout << "key: ";
            std::cin >> key;
            GetResult result = db.Get(key);
            if (result.status == GetStatus::FOUND) {
                std::cout << result.value << std::endl;
            } else {
                std::cout << "Not found." << std::endl;
            }
        } else if (command == "help") {
            std::cout << "Available commands: put, get, help, exit" << std::endl;
        } else if (command == "exit") {
            break;
        } else {
            std::cout << "Unknown command. Type 'help'." << std::endl;
        }
        std::cout << "Enter command: ";
    }
    return 0;
}