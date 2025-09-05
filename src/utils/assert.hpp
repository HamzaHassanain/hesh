#pragma once

#include "except.hpp"
namespace hh
{
    void assert(bool condition, const std::string &message = "")
    {
        if (!condition)
        {
            // std::cerr << "! Assertion failed";
            // if (!message.empty())
            // {
            //     std::cerr << ": " << message;
            // }
            // std::cerr << std::endl;
            throw hh::bad_assert(message.empty() ? "Assertion failed" : message);
        }
    }
}