/**
 * @file exit.hpp
 * @brief Implementation of the exit built-in command for Hesh shell
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the exit_cmd class which implements the shell's exit functionality.
 * The exit command allows users to terminate the shell with an optional exit code.
 *
 * Usage: exit [exit_code]
 * - exit       : Exit with status 0 (success)
 * - exit 5     : Exit with status 5
 * - exit abc   : Exit with status 1 (invalid argument)
 */

#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "cmd.hpp"

namespace hh
{
    /// Command identifier for the exit builtin
    const std::string CMD_EXIT = "exit";

    /**
     * @class exit_cmd
     * @brief Implements the exit built-in command
     *
     * The exit command terminates the shell process with an optional exit code.
     * If no exit code is provided, it defaults to 0 (success).
     * If an invalid exit code is provided, it exits with status 1.
     *
     * Features:
     * - Graceful shell termination
     * - Custom exit codes for scripting
     * - Error handling for invalid arguments
     *
     * @extends cmd Base command class
     */
    class exit_cmd : public cmd
    {
    public:
        /**
         * @brief Constructor for exit command
         *
         * Initializes the exit command with its name and description.
         */
        exit_cmd() : cmd(CMD_EXIT, "a shell builtin") {}

        /**
         * @brief Handle the exit command execution
         *
         * Processes the exit command with optional exit code parameter.
         * The function validates the arguments and terminates the shell
         * with the appropriate exit status.
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "exit"
         *             args[1] (optional) should be numeric exit code
         * @param piped_command Unused - exit doesn't support piping
         *
         * Exit behaviors:
         * - No arguments: exits with status 0
         * - Valid numeric argument: exits with that status
         * - Invalid argument: exits with status 1
         * - Wrong number of arguments: exits with status 0
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                // Validate command format: should be exactly "exit [exit_code]"
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_EXIT, "Invalid exit code");

                // Parse the exit code from the second argument
                int exit_code = std::stoi(args[1]->getValue());
                std::exit(exit_code);
            }
            catch (const hh::bad_assert &e)
            {
                // Invalid command format - exit with default status
                std::exit(0);
            }
            catch (const std::invalid_argument &e)
            {
                // Non-numeric exit code provided - exit with error status
                std::exit(1);
            }
            catch (const std::exception &e)
            {
                // Any other error - exit with error status
                std::exit(1);
            }
        }
    };
}