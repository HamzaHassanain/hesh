#pragma once
#include <stdexcept>
#include <string>

namespace hh
{

    class bad_assert : public std::runtime_error
    {
        std::string message;

    public:
        explicit bad_assert(const std::string &message)
            : std::runtime_error(message), message(message)
        {
        }
    };

    class unknown_command : public std::runtime_error
    {
        std::string message;

    public:
        explicit unknown_command(const std::string &message)
            : std::runtime_error(message), message(message)
        {
        }
    };

};