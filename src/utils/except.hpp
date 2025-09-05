/**
 * @file except.hpp
 * @brief Custom exception classes for Hesh shell error handling
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file defines custom exception classes used throughout the Hesh shell
 * for specific error conditions. These exceptions provide more semantic
 * meaning than generic standard library exceptions.
 */

#pragma once
#include <stdexcept>
#include <string>

namespace hh
{
    /**
     * @class bad_assert
     * @brief Exception thrown when assertion conditions fail
     *
     * This exception is thrown by the hh::assert() function when a
     * condition check fails. It provides more controlled error handling
     * than traditional assert macros, allowing the shell to continue
     * operation after handling the error gracefully.
     *
     * Used primarily for:
     * - Command argument validation
     * - Input format checking
     * - Precondition verification
     *
     * @extends std::runtime_error
     */
    class bad_assert : public std::runtime_error
    {
        /// Detailed error message describing the assertion failure
        std::string message;

    public:
        /**
         * @brief Constructor for assertion failure exception
         *
         * @param message Descriptive error message explaining the assertion failure
         */
        explicit bad_assert(const std::string &message)
            : std::runtime_error(message), message(message)
        {
        }
    };

    /**
     * @class unknown_command
     * @brief Exception thrown when a command cannot be found or resolved
     *
     * This exception is used when the command system encounters a command
     * that doesn't exist in the registry of built-in or external commands.
     * While currently defined, it's primarily reserved for future extensions
     * to the command resolution system.
     *
     * Potential use cases:
     * - Enhanced command lookup error handling
     * - Plugin system command resolution failures
     * - Dynamic command loading errors
     *
     * @extends std::runtime_error
     */
    class unknown_command : public std::runtime_error
    {
        /// Detailed error message describing the command resolution failure
        std::string message;

    public:
        /**
         * @brief Constructor for unknown command exception
         *
         * @param message Descriptive error message explaining why the command couldn't be found
         */
        explicit unknown_command(const std::string &message)
            : std::runtime_error(message), message(message)
        {
        }
    };
}