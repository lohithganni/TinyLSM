#ifndef SERIALIZER_H
#define SERIALIZER_H

#include <iostream>
#include <string>
#include <cstdint>
#include <type_traits>
#include <stdexcept>


/*
 * Primary template.
 *
 * We only allow trivially-copyable types here.
 *
 * Examples:
 *     int
 *     uint64_t
 *     double
 *
 * std::string has its own specialization below.
 */
template <typename T>
struct Serializer
{
    static void Write(
        std::ostream& out,
        const T& value
    )
    {
        static_assert(
            std::is_trivially_copyable<T>::value,
            "Type is not supported by Serializer"
        );

        out.write(
            reinterpret_cast<const char*>(&value),
            sizeof(T)
        );

        if (!out) {
            throw std::runtime_error(
                "Failed to serialize value"
            );
        }
    }


    static T Read(std::istream& in)
    {
        static_assert(
            std::is_trivially_copyable<T>::value,
            "Type is not supported by Serializer"
        );

        T value{};

        in.read(
            reinterpret_cast<char*>(&value),
            sizeof(T)
        );

        if (!in) {
            throw std::runtime_error(
                "Failed to deserialize value"
            );
        }

        return value;
    }
};


/*
 * std::string specialization.
 *
 * Strings cannot be serialized by simply writing
 * sizeof(std::string), because std::string contains
 * internal state/pointers.
 *
 * Format:
 *
 *     [string size][string bytes]
 */
template <>
struct Serializer<std::string>
{
    static void Write(
        std::ostream& out,
        const std::string& value
    )
    {
        uint64_t size = value.size();

        // Write string length
        out.write(
            reinterpret_cast<const char*>(&size),
            sizeof(size)
        );

        // Write string data
        out.write(
            value.data(),
            size
        );

        if (!out) {
            throw std::runtime_error(
                "Failed to serialize string"
            );
        }
    }


    static std::string Read(std::istream& in)
    {
        uint64_t size;

        // Read string length
        in.read(
            reinterpret_cast<char*>(&size),
            sizeof(size)
        );

        if (!in) {
            throw std::runtime_error(
                "Failed to read string size"
            );
        }

        std::string value(size, '\0');

        // Read string data
        in.read(
            value.data(),
            size
        );

        if (!in) {
            throw std::runtime_error(
                "Failed to deserialize string"
            );
        }

        return value;
    }
};


#endif