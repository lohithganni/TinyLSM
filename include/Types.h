#ifndef TYPES_H
#define TYPES_H

#include <string>

enum class GetStatus
{
    FOUND,
    NOT_FOUND,
    DELETED
};

template <typename V>
struct GetResult
{
    V value;
    GetStatus status;
};

#endif