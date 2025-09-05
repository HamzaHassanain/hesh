/**
 * @file commander.hpp
 * @brief Command registry and management system using Singleton pattern and Trie data structure
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the commander class which serves as the central command registry
 * for the Hesh shell. It manages both built-in commands and external executables found
 * in the system PATH, providing efficient lookup and completion functionality.
 *
 * Key features:
 * - Singleton pattern for global command access
 * - Trie-based storage for O(m) command lookup
 * - Automatic PATH scanning for external commands
 * - Tab completion support with prefix matching
 * - Thread-safe command registration and lookup
 * - Executable permission checking
 */

#pragma once

#include <unordered_map>
#include <functional>
#include <vector>
#include <string>
#include <utility>
#include <optional>
#include <filesystem>
#include <iostream>

#include "../utils/except.hpp"
#include "../utils/trie.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"

#include "cmd.hpp"
#include "external_cmd.hpp"

namespace hh
{
    /// Global HOME directory path from environment
    const char *HOME = std::getenv("HOME");

    /**
     * @class commander
     * @brief Singleton command registry managing all shell commands
     *
     * The commander class implements a centralized command registry that manages
     * both built-in shell commands and external executable programs. It uses the
     * Singleton pattern to ensure global access and a Trie data structure for
     * efficient command lookup and tab completion.
     *
     * **Design Patterns**:
     * - **Singleton**: Global access to command registry
     * - **Registry**: Central storage for all available commands
     * - **Strategy**: Unified interface for different command types
     *
     * **Performance Characteristics**:
     * - Command lookup: O(m) where m = command name length
     * - Prefix search: O(p + k) where p = prefix length, k = results
     * - Registration: O(m) per command
     * - Memory: Efficient shared prefix storage in Trie
     *
     * **Thread Safety**:
     * - Trie operations are thread-safe with shared_mutex
     * - Singleton initialization is thread-safe (C++11+)
     * - External command scanning may not be thread-safe
     *
     * **Use Cases**:
     * - Command execution: Fast lookup by name
     * - Tab completion: Prefix-based command suggestions
     * - Command discovery: Automatic external command registration
     * - Type identification: Distinguish built-in vs external commands
     */
    class commander
    {
    private:
        /// Trie data structure storing command name -> command object mappings
        Trie<std::shared_ptr<cmd>> cmds_trie;

        /**
         * @brief Private constructor to enforce Singleton pattern
         *
         * Prevents direct instantiation of commander objects.
         * Use getInstance() to access the singleton instance.
         */
        commander() = default;

        // Delete copy operations to enforce Singleton pattern
        commander(const commander &) = delete;
        commander &operator=(const commander &) = delete;

        // Delete move operations to enforce Singleton pattern
        commander(commander &&) = delete;
        commander &operator=(commander &&) = delete;

    public:
        /**
         * @brief Get the singleton instance of commander
         *
         * Implements thread-safe lazy initialization of the singleton.
         * The instance is guaranteed to be destroyed at program termination.
         *
         * @return Reference to the singleton commander instance
         *
         * **Thread Safety**: C++11 guarantees thread-safe static initialization
         * **Lifetime**: Instance persists until program termination
         */
        static commander &getInstance()
        {
            static commander instance; // Guaranteed to be destroyed and instantiated on first use
            return instance;
        }

        /**
         * @brief Attempt to retrieve a command by name
         *
         * Performs efficient O(m) lookup in the Trie structure to find
         * a command by its exact name.
         *
         * @param cmd Command name to look up
         * @return Optional containing shared_ptr to command if found, nullopt otherwise
         *
         * **Performance**: O(m) where m = command name length
         * **Thread Safety**: Read operation, safe with multiple concurrent calls
         *
         * **Usage Example**:
         * ```cpp
         * if (auto command = cmder.try_get("echo")) {
         *     command.value()->func("echo Hello World");
         * }
         * ```
         */
        std::optional<std::shared_ptr<cmd>> try_get(const std::string &cmd)
        {
            return cmds_trie.search(cmd);
        }

        /**
         * @brief Get all commands matching a given prefix
         *
         * Efficiently retrieves all command names that start with the
         * specified prefix. Used primarily for tab completion functionality.
         *
         * @param prefix String prefix to match against command names
         * @return Vector of command names matching the prefix
         *
         * **Performance**: O(p + k) where p = prefix length, k = number of matches
         * **Thread Safety**: Read operation, safe with concurrent access
         *
         * **Usage Example**:
         * ```cpp
         * auto matches = cmder.get_cmds_with_prefix("ec");
         * // Returns: any command starting with "ec"
         * ```
         */
        std::vector<std::string> get_cmds_with_prefix(const std::string &prefix)
        {
            return cmds_trie.get_keys_with_prefix(prefix);
        }

        /**
         * @brief Register a new command in the registry
         *
         * Adds a command object to the Trie-based registry, making it
         * available for lookup and execution. Used for both built-in
         * commands and external executables.
         *
         * @param command Shared pointer to command object to register
         *
         * **Performance**: O(m) where m = command name length
         * **Thread Safety**: Write operation, requires exclusive access
         *
         * **Usage Example**:
         * ```cpp
         * cmder.register_cmd(std::make_shared<echo_cmd>());
         * cmder.register_cmd(std::make_shared<external_cmd>("ls", "/bin/ls", "/bin/ls"));
         * ```
         */
        void register_cmd(std::shared_ptr<cmd> command)
        {
            cmds_trie.insert(command->get_name(), command);
        }

        /**
         * @brief Register all executable commands found in a directory path
         *
         * Scans the specified directory for executable files and automatically
         * registers them as external commands. This is used to populate the
         * command registry with all available system commands from PATH.
         *
         * @param path Directory path to scan for executable files
         *
         * **Process**:
         * 1. **Directory Iteration**: Scan all files in the directory
         * 2. **Permission Check**: Verify files have execute permissions
         * 3. **Command Creation**: Create external_cmd wrappers
         * 4. **Registration**: Add to the command registry
         *
         * **Error Handling**:
         * - Filesystem errors (permission denied, etc.) are caught and ignored
         * - Non-existent directories are handled gracefully
         * - Individual file access errors don't stop the scan
         *
         * **Performance**: O(n*m) where n = files in directory, m = average filename length
         *
         * **Usage Example**:
         * ```cpp
         * cmder.register_cmds("/bin");     // Register system commands
         * cmder.register_cmds("/usr/bin"); // Register user commands
         * ```
         */
        void register_cmds(const std::string &path)
        {
            try
            {
                // Iterate over all entries in the directory
                for (const auto &entry : std::filesystem::directory_iterator(path))
                {
                    // Check if file has execute permissions for owner
                    bool is_exec = (entry.status().permissions() & std::filesystem::perms::owner_exec) != std::filesystem::perms::none;

                    // Only register regular executable files
                    if (entry.is_regular_file() && is_exec)
                    {
                        std::string cmd_name = entry.path().filename().string();
                        std::string cmd_path = entry.path().string();

                        // Register the external command with full path information
                        register_cmd(std::make_shared<external_cmd>(cmd_name, cmd_path, cmd_path));
                    }
                }
            }
            catch (const std::filesystem::filesystem_error &e)
            {
                // Silently handle filesystem errors (permission denied, etc.)
                // Commented out to avoid cluttering output during PATH scanning
                // std::cerr << "! Filesystem error: " << e.what() << std::endl;
            }
            catch (const std::exception &e)
            {
                // Handle any other exceptions during directory scanning
                // Commented out to avoid cluttering output during PATH scanning
                // std::cerr << "! Exception: " << e.what() << std::endl;
            }
        }

        /**
         * @brief Destructor
         *
         * Default destructor handles cleanup of the Trie and all registered commands.
         * Shared pointers ensure proper cleanup of command objects.
         */
        ~commander() = default;
    };

    /// Global singleton instance accessor
    /// Provides convenient access to the command registry throughout the shell
    commander &cmder = commander::getInstance();
}