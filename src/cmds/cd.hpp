/**
 * @file cd.hpp
 * @brief Implementation of the cd (change directory) built-in command
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the cd_cmd class which implements the shell's directory navigation.
 * The cd command changes the current working directory, supporting absolute paths,
 * relative paths, and home directory shortcuts.
 *
 * Usage: cd <directory>
 * - cd /home/user    : Change to absolute path
 * - cd ..            : Change to parent directory
 * - cd ~             : Change to home directory
 * - cd ~/Documents   : Change to subdirectory of home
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

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/style.hpp"
#include "cmd.hpp"

namespace hh
{
    /// Command identifier for the cd builtin
    const std::string CMD_CD = "cd";

    /**
     * @class cd_cmd
     * @brief Implements the cd (change directory) built-in command
     *
     * The cd command provides directory navigation functionality for the shell.
     * It supports various path formats and automatically expands the home directory
     * shortcut (~) to the actual home path.
     *
     * Features:
     * - Absolute and relative path navigation
     * - Home directory expansion (~ → /home/username)
     * - Parent directory navigation (..)
     * - Error handling for invalid paths
     * - Integration with shell prompt system
     *
     * Note: cd command cannot be piped as it affects the shell's working directory
     *
     * @extends cmd Base command class
     */
    class cd_cmd : public cmd
    {
    public:
        /**
         * @brief Constructor for cd command
         *
         * Initializes the cd command with its name and description.
         */
        cd_cmd() : cmd(CMD_CD, "a shell builtin") {}

        /**
         * @brief Handle the cd command execution
         *
         * Changes the current working directory to the specified path.
         * Supports home directory expansion and validates the target directory.
         *
         * @param args Vector of tokenized command arguments
         *             args[0] should be "cd"
         *             args[1] should be the target directory path
         * @param piped_command Unused - cd cannot be meaningfully piped
         *
         * Path handling:
         * - Expands ~ to home directory using replace_delta_with_home_directory()
         * - Uses std::filesystem::current_path() to change directory
         * - Validates directory existence and accessibility
         *
         * Error handling:
         * - Invalid argument count
         * - Non-existent directories
         * - Permission denied errors
         */
        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                // Validate command format: should be exactly "cd <directory>"
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_CD,
                           "Invalid cd command. Usage: cd <directory>");

                // Extract the target directory path
                std::string arg = args[1]->getValue();

                // Expand home directory shortcut (~) to actual home path
                replace_delta_with_home_directory(arg);

                // Attempt to change the current working directory
                std::filesystem::current_path(arg);
            }
            catch (const hh::bad_assert &e)
            {
                // Command format validation failed
                *out_stream << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                // Directory change failed (usually due to non-existent path or permissions)
                *out_stream << "cd: " << args[1]->getValue() << ": No such file or directory" << std::endl;
            }
        }
    };
}