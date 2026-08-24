#include <iostream>
#include <string>
#include "DB.h"

const int maxMemTableSize = 1000;

int main() {
    DB db(maxMemTableSize);

    db.Put("a", "apple");
    db.Put("x","logan");
    GetResult result = db.Get("a");
    std::cout<<result.value;

    return 0;
}