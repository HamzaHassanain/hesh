/**
 * @file echo.hpp
 * @brief Implementation of the echo built-in command for text output
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the echo_cmd class which implements the shell's echo functionality.
 * The echo command outputs text arguments separated by spaces, similar to the standard
 * Unix echo command.
 *
 * Usage: echo [args...]
 * - echo Hello World        : Outputs "Hello World"
 * - echo "Hello World"      : Outputs "Hello World"
 * - echo Hello > file.txt   : Redirects output to file
 * - echo Hello | grep H     : Pipes output to grep command
 */

#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <fstream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{
    /// Command identifier for the echo builtin
    const std::string CMD_ECHO = "echo";

    /**
     * @class echo_cmd
     * @brief Implements the echo built-in command for text output
     *
     * The echo command outputs its arguments separated by spaces, followed by a newline.
     * It supports output redirection and piping, making it useful for generating text
     * output that can be processed by other commands or saved to files.
     *
     * Features:
     * - Outputs multiple arguments separated by spaces
     * - Adds automatic newline at the end
     * - Supports output redirection (>, >>, 2>, etc.)
     * - Supports piping to other commands
     * - Handles quoted arguments properly
     * - Robust error handling
     *
     * @extends cmd Base command class
     */
    class echo_cmd : public cmd
    {
    public:
        /**
         * @brief Constructor for echo command
         *
         * Initializes the echo command with its name and description.
         */
        echo_cmd() : cmd(CMD_ECHO, "a shell builtin") {}

        /**
         * @brief Handle the echo command execution
         *
         * Processes all arguments after "echo" and outputs them as a space-separated
         * string. Supports both direct output and piping to other commands.
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "echo"
         *             args[1..n] are the text arguments to output
         * @param piped_command If not empty, pipes output to this command
         *
         * Behavior:
         * - Concatenates all string arguments with spaces
         * - Ignores non-string tokens (like redirection operators)
         * - Adds newline for piped commands to match standard echo behavior
         * - Outputs to configured output stream or pipes to next command
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                // Validate command format: should be at least "echo"
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_ECHO,
                           "Invalid echo command");

                std::stringstream ss;

                // Process all arguments after "echo"
                for (size_t i = 1; i < args.size(); ++i)
                {
                    // Only process string tokens, skip redirection operators
                    if (args[i]->getType() != hh::TokenType::STRING)
                    {
                        break; // Stop at first non-string token (likely redirection)
                    }

                    // Add space separator between arguments (except for first)
                    if (i > 1)
                        ss << " ";

                    // Add the argument value
                    ss << args[i]->getValue();
                }

                // Handle output - either pipe to next command or output directly
                if (!piped_command.empty())
                {
                    // Add newline to match echo's normal behavior when piping
                    execute_piped_command(ss.str() + "\n", piped_command);
                }
                else
                {
                    // No pipe, just output normally with newline
                    *out_stream << ss.str() << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                // Command format validation failed
                *err_stream << "echo : " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                // Any other error during echo processing
                *err_stream << "echo : " << e.what() << "." << std::endl;
            }
        }
    };
}
