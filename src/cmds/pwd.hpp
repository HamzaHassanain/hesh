/**
 * @file pwd.hpp
 * @brief Implementation of the pwd (print working directory) built-in command
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the pwd_cmd class which implements the shell's pwd functionality.
 * The pwd command displays the current working directory path.
 *
 * Usage: pwd
 * - Outputs the absolute path of the current working directory
 * - Supports output redirection and piping
 */

#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <filesystem>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{
    /// Command identifier for the pwd builtin
    const std::string CMD_PWD = "pwd";

    /**
     * @class pwd_cmd
     * @brief Implements the pwd (print working directory) built-in command
     *
     * The pwd command outputs the absolute path of the current working directory.
     * It supports output redirection and piping like other shell commands.
     *
     * Features:
     * - Displays current working directory path
     * - Supports output redirection (>, >>)
     * - Supports piping to other commands
     * - Error handling for filesystem access issues
     *
     * @extends cmd Base command class
     */
    class pwd_cmd : public cmd
    {
    public:
        /**
         * @brief Constructor for pwd command
         *
         * Initializes the pwd command with its name and description.
         */
        pwd_cmd() : cmd(CMD_PWD, "a shell builtin") {}

        /**
         * @brief Handle the pwd command execution
         *
         * Retrieves and outputs the current working directory path.
         * Supports both direct output and piping to other commands.
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "pwd"
         *             No additional arguments expected
         * @param piped_command If not empty, pipes output to this command
         *
         * Behavior:
         * - Gets current working directory using std::filesystem
         * - Outputs to stdout or pipes to next command
         * - Handles filesystem errors gracefully
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                // Validate command format: should be exactly "pwd"
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_PWD,
                           "Invalid pwd command. Usage: pwd");

                // Get the current working directory path
                std::string current_path = std::filesystem::current_path();

                // Handle output - either pipe to next command or output directly
                if (!piped_command.empty())
                {
                    // Execute the piped command with our output as input
                    execute_piped_command(current_path, piped_command);
                }
                else
                {
                    // No pipe, just output normally to configured output stream
                    *out_stream << current_path << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                // Command format validation failed
                *err_stream << "! Bad assertion: " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                // Filesystem or other system error
                *err_stream << "! Error: " << e.what() << "." << std::endl;
            }
        }
    };
}