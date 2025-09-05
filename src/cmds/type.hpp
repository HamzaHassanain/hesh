/**
 * @file type.hpp
 * @brief Implementation of the type built-in command for command identification
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the type_cmd class which implements the shell's type functionality.
 * The type command identifies whether a command is a built-in or external command
 * and provides information about its location or nature.
 *
 * Usage: type <command_name>
 * - type echo    : Shows "echo is a shell builtin"
 * - type ls      : Shows "ls is /bin/ls" (or appropriate path)
 * - type unknown : Shows "unknown: not found"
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
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{
    /// Command identifier for the type builtin
    const std::string CMD_TYPE = "type";

    /**
     * @class type_cmd
     * @brief Implements the type built-in command for command identification
     *
     * The type command helps users identify the nature of commands in their shell.
     * It distinguishes between built-in commands and external executables,
     * providing information about command location and type.
     *
     * Features:
     * - Identifies built-in vs external commands
     * - Shows command descriptions for built-ins
     * - Shows full paths for external commands
     * - Supports output redirection and piping
     * - Handles unknown commands gracefully
     *
     * @extends cmd Base command class
     */
    class type_cmd : public cmd
    {
    public:
        /**
         * @brief Constructor for type command
         *
         * Initializes the type command with its name and description.
         */
        type_cmd() : cmd(CMD_TYPE, "a shell builtin") {}

        /**
         * @brief Handle the type command execution
         *
         * Looks up the specified command in the command registry and reports
         * its type and location. Supports both built-in and external commands.
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "type"
         *             args[1] should be the command name to check
         * @param piped_command If not empty, pipes output to this command
         *
         * Output formats:
         * - Built-in: "command_name is a shell builtin"
         * - External: "command_name is /path/to/executable"
         * - Unknown: "command_name: not found"
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                // Validate command format: should be exactly "type <command_name>"
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_TYPE,
                           "Invalid type command. Usage: type <command>");

                // Extract the command name to look up
                std::string cmd_name = args[1]->getValue();

                std::stringstream ss;

                // Look up the command in the command registry
                if (auto it = cmder.try_get(cmd_name); it)
                {
                    // Command found - report its type and description
                    ss << cmd_name << " is " << it.value()->get_what();
                }
                else
                {
                    // Command not found in registry
                    ss << cmd_name << ": not found";
                }

                // Handle output - either pipe to next command or output directly
                if (!piped_command.empty())
                {
                    // Execute the piped command with our output as input
                    execute_piped_command(ss.str(), piped_command);
                }
                else
                {
                    // No pipe, just output normally to configured output stream
                    *out_stream << ss.str() << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                // Command format validation failed
                *err_stream << "type: " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                // Any other error during command lookup
                *err_stream << "type: " << e.what() << "." << std::endl;
            }
        }
    };
}
