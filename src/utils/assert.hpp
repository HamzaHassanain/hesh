/**
 * @file assert.hpp
 * @brief Custom assertion utility for Hesh shell
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file provides a custom assertion mechanism for the Hesh shell that
 * uses exceptions instead of terminating the program. This allows for
 * graceful error handling and recovery in shell commands.
 */

#pragma once

#include "except.hpp"

namespace hh
{
    /**
     * @brief Custom assertion function with exception-based error handling
     *
     * This function provides assertion functionality that throws exceptions
     * instead of terminating the program. This is crucial for a shell
     * environment where individual command failures should not crash
     * the entire shell.
     *
     * @param condition Boolean condition to check
     * @param message Optional error message describing the assertion failure
     *
     * @throws hh::bad_assert If the condition is false
     *
     * Usage examples:
     * ```cpp
     * hh::assert(args.size() >= 1, "Command requires at least one argument");
     * hh::assert(file.is_open(), "Failed to open configuration file");
     * hh::assert(exit_code >= 0, "Exit code must be non-negative");
     * ```
     *
     * Benefits over traditional assert():
     * - Non-fatal: allows shell to continue after handling error
     * - Descriptive: provides meaningful error messages
     * - Catchable: can be handled with try-catch blocks
     * - Consistent: integrates with shell's error handling system
     */
    void assert(bool condition, const std::string &message = "")
    {
        if (!condition)
        {
            // Previous debug output has been removed for cleaner operation
            // Commented code was used during development:
            // std::cerr << "! Assertion failed";
            // if (!message.empty())
            // {
            //     std::cerr << ": " << message;
            // }
            // std::cerr << std::endl;

            // Throw custom exception with descriptive message
            throw hh::bad_assert(message.empty() ? "Assertion failed" : message);
        }
    }
}