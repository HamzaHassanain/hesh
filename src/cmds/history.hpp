/**
 * @file history.hpp
 * @brief Implementation of the history built-in command for command history management
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the history_cmd class which implements comprehensive command history
 * functionality using GNU Readline's history system. It provides commands for viewing,
 * managing, and persisting command history.
 *
 * Usage:
 * - history         : Show all history
 * - history 10      : Show last 10 commands
 * - history -r file : Read history from file
 * - history -w file : Write history to file
 * - history -a file : Append new history to file
 */

#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <fstream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/style.hpp"
#include "cmd.hpp"

// GNU Readline history functions
#include <readline/history.h>

namespace hh
{
    /// Command identifier for the history builtin
    const std::string CMD_HISTORY = "history";

    /**
     * @class history_cmd
     * @brief Implements the history built-in command for command history management
     *
     * The history command provides comprehensive command history functionality,
     * allowing users to view, search, and manage their command history. It integrates
     * with GNU Readline's history system for persistent storage and retrieval.
     *
     * Features:
     * - Display command history with line numbers
     * - Limit display to last N commands
     * - Read history from external files
     * - Write current history to files
     * - Append new commands to history files
     * - Support for output redirection and piping
     * - Home directory path expansion (~)
     *
     * Command formats:
     * - history [n]      : Show last n commands (or all if n omitted)
     * - history -r file  : Read and load history from file
     * - history -w file  : Write current history to file
     * - history -a file  : Append new history entries to file
     *
     * @extends cmd Base command class
     */
    class history_cmd : public cmd
    {
        /// Tracks the last index appended to files for -a option
        int last_appended_index = 0;

    public:
        /**
         * @brief Constructor for history command
         *
         * Initializes the history command with its name and description.
         */
        history_cmd() : cmd(CMD_HISTORY, "a shell builtin") {}

        /**
         * @brief Handle the history command execution
         *
         * Processes various history command formats and performs the appropriate
         * history operation (display, read, write, or append).
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "history"
         *             args[1] (optional) can be:
         *                     - number: limit for display
         *                     - flag: -r, -w, or -a
         *             args[2] (for flags) should be filename
         * @param piped_command If not empty, pipes output to this command
         *
         * Operations:
         * 1. Display: Shows formatted history with line numbers
         * 2. Read (-r): Clears current history and loads from file
         * 3. Write (-w): Saves entire current history to file
         * 4. Append (-a): Adds only new entries since last append
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                // Validate basic command format
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_HISTORY,
                           "Invalid history command. Usage: history <n>");

                // Get the current history list from GNU Readline
                HIST_ENTRY **the_list = history_list();

                // Handle different command formats
                if (args.size() <= 2)
                {
                    // Format: history [n] - Display history

                    int n = history_length; // Default: show all history
                    if (args.size() == 2)
                    {
                        // Parse the number of entries to show
                        n = std::stoi(args[1]->getValue());
                        hh::assert(n >= 0, "Invalid number of history entries");
                    }

                    std::stringstream ss;

                    // Calculate starting index for display
                    int start = (n > history_length) ? 0 : history_length - n;

                    // Format and collect history entries
                    for (int i = start; i < history_length && the_list[i] != nullptr; ++i)
                    {
                        ss << "    " << i + 1 << " " << the_list[i]->line << std::endl;
                    }

                    // Handle output - either pipe or direct display
                    if (!piped_command.empty())
                    {
                        // Execute the piped command with our output as input
                        execute_piped_command(ss.str(), piped_command);
                    }
                    else
                    {
                        *out_stream << ss.str();
                    }
                }
                else if (args.size() == 3)
                {
                    // Format: history <flag> <file> - File operations

                    std::string flag = args[1]->getValue();
                    std::string file_path = args[2]->getValue();

                    if (flag == "-r")
                    {
                        // Read history from file
                        // Clear the current history first
                        clear_history();

                        // Add the history command itself to new history
                        add_history((std::string("history -r ") + file_path).c_str());

                        // Read and load history from specified file
                        read_history(file_path.c_str());
                    }
                    else if (flag == "-w")
                    {
                        // Write entire current history to file
                        write_history(file_path.c_str());
                    }
                    else if (flag == "-a")
                    {
                        // Append new history entries to file
                        std::string abs_path = file_path;

                        // Expand home directory shortcut if present
                        replace_delta_with_home_directory(abs_path);

                        // Open file in append mode
                        std::fstream file(abs_path, std::ios::app);
                        if (file.is_open())
                        {
                            // Append only new entries since last append
                            for (int i = last_appended_index; i < history_length; ++i)
                            {
                                if (the_list[i] != nullptr)
                                {
                                    file << the_list[i]->line << std::endl;
                                }
                            }
                            // Update the last appended index
                            last_appended_index = history_length;
                            file.close();
                        }
                        else
                        {
                            *out_stream << "history: " << file_path << ": No such file or directory" << std::endl;
                        }
                    }
                }
            }
            catch (const hh::bad_assert &e)
            {
                // Command format or argument validation failed
                *out_stream << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                // File operation or other system error
                *out_stream << "cd: " << args[1]->getValue() << ": No such file or directory" << std::endl;
            }
        }
    };
}