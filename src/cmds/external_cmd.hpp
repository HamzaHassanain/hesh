/**
 * @file external_cmd.hpp
 * @brief Implementation of external command execution wrapper
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the external_cmd class which wraps external executable commands
 * found in the system PATH. It provides a unified interface for executing external
 * programs through the shell's command system.
 *
 * External commands are discovered by scanning directories in the PATH environment
 * variable for executable files. Each discovered executable is wrapped in an
 * external_cmd instance for consistent handling alongside built-in commands.
 */

#pragma once

#include <vector>
#include <string>
#include <iostream>

#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{
    /**
     * @class external_cmd
     * @brief Wrapper class for external executable commands
     *
     * The external_cmd class provides a unified interface for executing external
     * programs found in the system PATH. It inherits from the base cmd class but
     * uses a simplified execution model that delegates to the system shell.
     *
     * Features:
     * - Wraps external executables in the command system
     * - Provides path information for type command
     * - Delegates execution to system() for full shell compatibility
     * - Supports all shell features (pipes, redirection, etc.) via system shell
     *
     * Design rationale:
     * - Uses system() for maximum compatibility with shell features
     * - Avoids reimplementing complex shell parsing and execution
     * - Leverages existing shell for pipe and redirection handling
     *
     * @extends cmd Base command class
     */
    class external_cmd : public cmd
    {
    private:
        /// Full filesystem path to the executable
        std::string cmd_path;

    public:
        /**
         * @brief Constructor for external command wrapper
         *
         * Creates a wrapper for an external executable command.
         *
         * @param name The command name (e.g., "ls", "grep")
         * @param what Description of the command (typically the full path)
         * @param path Full filesystem path to the executable
         */
        explicit external_cmd(const std::string &name, const std::string &what, const std::string &path)
            : cmd(name, what), cmd_path(path) {}

        /**
         * @brief Handle custom command processing (unused for external commands)
         *
         * This method is not used for external commands as they bypass the
         * standard token processing in favor of direct system() execution.
         * The func() method is overridden instead to handle the complete
         * command line directly.
         *
         * @param args Unused - tokenized arguments
         * @param piped_command Unused - piping handled by system shell
         */
        void custom_handle([[maybe_unused]] std::vector<std::shared_ptr<Token>> &args,
                           [[maybe_unused]] std::string &piped_command) override
        {
            // This function is not used for external commands
            // External commands use the overridden func() method instead
        }

        /**
         * @brief Execute the external command
         *
         * Executes the external command by passing the complete input string
         * to the system shell. This approach provides full compatibility with
         * shell features like piping, redirection, and complex command lines.
         *
         * @param input Complete command line string to execute
         *
         * Benefits of using system():
         * - Full shell feature compatibility (pipes, redirection, etc.)
         * - No need to reimplement complex shell parsing
         * - Handles environment variables, globbing, and other shell features
         * - Provides familiar behavior for users
         *
         * Note: Uses std::system() which creates a new shell process to
         * execute the command. This ensures maximum compatibility but
         * may have slight performance overhead compared to direct exec().
         */
        void func(std::string input) override
        {
            // Delegate to system shell for full feature compatibility
            std::system(input.c_str());
        }
    };
}