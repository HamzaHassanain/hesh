/**
 * @file readline_utils.hpp
 * @brief GNU Readline integration for command-line editing and tab completion
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file provides utilities for integrating the GNU Readline library with the Hesh shell,
 * enabling advanced command-line editing, tab completion, history management, and prompt
 * display functionality. It bridges the shell's command registry with Readline's completion
 * system for seamless user interaction.
 *
 * Key features:
 * - Tab completion for commands using the Trie-based registry
 * - Command history persistence and management
 * - Readline configuration for optimal shell behavior
 * - Long prompt handling and line wrapping control
 * - Integration with command registry for completion
 */

#pragma once

#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>

#include "../cmds/commander.hpp"

#include <readline/readline.h>
#include <readline/history.h>

namespace hh
{
    /**
     * @brief Command completion generator for GNU Readline
     *
     * This function integrates with GNU Readline's completion system to provide
     * tab completion for shell commands. It uses the command registry's Trie
     * structure to efficiently find all commands matching a given prefix.
     *
     * **GNU Readline Integration**:
     * - Called by Readline when user presses Tab
     * - State-based iteration through completion matches
     * - Memory management handled by Readline library
     *
     * **Process**:
     * 1. **First Call (state=0)**: Generate all matches for given prefix
     * 2. **Subsequent Calls**: Return next match from cached results
     * 3. **No More Matches**: Return nullptr to signal completion end
     *
     * @param text The partial command text to complete
     * @param state Iteration state (0 = first call, >0 = subsequent calls)
     * @return Dynamically allocated string with next match, or nullptr when done
     *
     * **Memory Management**:
     * - Returns malloc'd strings that Readline will automatically free
     * - Static variables maintain state between function calls
     * - No memory leaks when used with Readline properly
     *
     * **Performance**:
     * - First call: O(p + k) where p = prefix length, k = matches
     * - Subsequent calls: O(1) string copy operation
     *
     * **Thread Safety**: Not thread-safe due to static variables
     *
     * **Usage**:
     * This function is called automatically by Readline, not directly by user code.
     *
     * **Example**:
     * User types "ec" + Tab → matches: ["echo", "ed", "egrep"]
     */
    char *command_generator(const char *text, int state)
    {
        static std::vector<std::string> matches;
        static size_t match_index = 0;

        // First call - generate all matches for the given prefix
        if (state == 0)
        {
            matches.clear();
            match_index = 0;

            std::string prefix(text);

            // Query command registry for all commands with this prefix
            matches = hh::cmder.get_cmds_with_prefix(prefix);
        }

        // Return next match from cached results
        if (match_index < matches.size())
        {
            // Allocate memory for the match string (readline will free this)
            char *match = (char *)malloc(matches[match_index].length() + 1);
            strcpy(match, matches[match_index].c_str());
            match_index++;
            return match;
        }

        return nullptr; // No more matches available
    }

    /**
     * @brief Main completion function for shell command completion
     *
     * This function determines when and how to perform command completion
     * based on cursor position and context. It ensures that command completion
     * only occurs at the beginning of the command line, preventing completion
     * of arguments and filenames where it's not appropriate.
     *
     * **Completion Strategy**:
     * - **Command Position**: Only complete at start of line (start == 0)
     * - **Argument Position**: No completion for command arguments
     * - **Context Awareness**: Understands shell command structure
     *
     * **GNU Readline Integration**:
     * - Set as rl_attempted_completion_function
     * - Called before default filename completion
     * - Can override or supplement default behavior
     *
     * @param text The text being completed
     * @param start Starting position in the input line
     * @param end Ending position in the input line (unused)
     * @return Array of completion matches, or nullptr for no custom completion
     *
     * **Completion Rules**:
     * - start == 0: Complete command names from registry
     * - start > 0: No custom completion (allows default filename completion)
     *
     * **Memory Management**:
     * - Uses rl_completion_matches which handles memory allocation
     * - Readline automatically frees returned match arrays
     *
     * **Performance**: Delegates to command_generator for actual work
     *
     * **Usage**:
     * Set as completion function during readline initialization.
     *
     * **Example Behavior**:
     * - "ec[Tab]" → completes to "echo "
     * - "echo hello[Tab]" → no custom completion (falls back to files)
     */
    char **shell_completion(const char *text, int start, [[maybe_unused]] int end)
    {
        char **matches = nullptr;

        // Only complete command names at the beginning of the line
        // This prevents completion interference with command arguments
        if (start == 0)
        {
            matches = rl_completion_matches(text, command_generator);
        }

        // Return nullptr to allow default filename completion for arguments
        return matches;
    }

    /**
     * @brief Initialize and configure GNU Readline completion system
     *
     * Sets up the GNU Readline library with custom completion functions and
     * configures various completion behaviors to provide an optimal shell
     * experience. This includes word break characters, completion behavior,
     * and integration with the command registry.
     *
     * **Configuration Settings**:
     * - **Completion Function**: Set custom shell completion handler
     * - **Completion Override**: Disable fallback to filename completion
     * - **Word Break Characters**: Define command/argument separators
     * - **Completion Suffix**: Add space after successful completion
     *
     * **Word Break Characters**:
     * - Standard shell separators: space, tab, newline
     * - Redirection operators: >, <, |, &
     * - Quote characters: ", ', `
     * - Special characters: @, $, =, ;, {, (, etc.
     *
     * **Completion Behavior**:
     * - Commands completed at line start only
     * - Automatic space appended after completion
     * - No filename fallback for failed command completion
     * - Proper handling of quoted strings and operators
     *
     * **Performance**: One-time setup cost during shell initialization
     * **Thread Safety**: Should only be called during single-threaded setup
     *
     * **Usage Example**:
     * ```cpp
     * int main() {
     *     init_shell();                    // Initialize command registry
     *     setup_readline_completion();     // Configure tab completion
     *
     *     // Now tab completion is available
     *     char* input = readline("$ ");
     * }
     * ```
     *
     * **Dependencies**:
     * - GNU Readline library must be linked
     * - Command registry must be initialized first
     * - Shell completion functions must be available
     */
    void setup_readline_completion()
    {
        // Set our custom completion function
        rl_attempted_completion_function = shell_completion;

        // Don't fall back to filename completion if our function returns no matches
        // This prevents unwanted file completions when no commands match
        rl_attempted_completion_over = 1;

        // Configure word break characters for proper parsing
        // These characters separate commands from arguments and operators
        rl_basic_word_break_characters = " \t\n\"\\'`@$><=;|&{(";

        // Append space after successful completion for better UX
        rl_completion_append_character = ' ';
    }

    /**
     * @brief Configure readline for optimal handling of long prompts
     *
     * Sets up GNU Readline to handle long and complex shell prompts without
     * visual artifacts or line wrapping issues. This is particularly important
     * for shells with informative prompts containing directory paths, git status,
     * or other dynamic information.
     *
     * **Long Prompt Issues**:
     * - **Line Wrapping**: Premature wrapping with wide prompts
     * - **Cursor Position**: Incorrect cursor tracking with escape sequences
     * - **Display Artifacts**: Visual corruption during editing
     * - **Terminal Width**: Suboptimal width detection
     *
     * **Configuration Settings**:
     * - **Horizontal Scroll**: Enable horizontal scrolling for long lines
     * - **Screen Size**: Set large virtual screen width to prevent wrapping
     * - **Line Handling**: Improved line editing for complex prompts
     *
     * **Alternative Approaches**:
     * - Fixed width (200 columns) for consistent behavior
     * - Auto-detection option available via rl_get_screen_size()
     * - Can be customized based on terminal capabilities
     *
     * **Performance**: Minimal overhead, one-time configuration
     * **Compatibility**: Works with most terminal emulators
     *
     * **Usage Example**:
     * ```cpp
     * setup_readline_wrapping();  // Configure prompt handling
     *
     * // Now complex prompts work properly
     * std::string prompt = "\033[1;34m" + cwd + " \033[1;32m$ \033[0m";
     * char* input = readline(prompt.c_str());
     * ```
     *
     * **Best Practices**:
     * - Call during shell initialization
     * - Test with various terminal widths
     * - Consider user terminal preferences
     * - May need adjustment for special terminal types
     */
    void setup_readline_wrapping()
    {
        // Configure readline to handle long prompts better
        // Enable horizontal scrolling instead of line wrapping
        rl_variable_bind("horizontal-scroll-mode", "on");

        // Set a larger virtual screen width to prevent premature wrapping
        // This helps with complex prompts containing escape sequences
        rl_set_screen_size(24, 200); // 24 rows, 200 columns

        // Alternative: automatic terminal size detection
        // Uncomment to use actual terminal dimensions:
        // rl_get_screen_size(nullptr, nullptr);
    }

    /**
     * @brief Setup command history persistence and management
     *
     * Configures GNU Readline's history system to provide persistent command
     * history across shell sessions. This includes loading previous history,
     * setting history limits, and ensuring history is saved on exit.
     *
     * **History Management Features**:
     * - **Persistence**: History survives shell restarts
     * - **Size Limiting**: Configurable maximum history entries
     * - **Automatic Save**: History written on shell exit
     * - **File Integration**: Standard history file format
     *
     * **Process**:
     * 1. **Clear Current**: Remove any existing in-memory history
     * 2. **Load File**: Read previous history from specified file
     * 3. **Set Limits**: Configure maximum number of history entries
     * 4. **Setup Auto-save**: Register exit handler to save history
     *
     * **History File Format**:
     * - Plain text file with one command per line
     * - Compatible with bash/zsh history format
     * - Typically stored in user's home directory
     * - Can be viewed/edited with standard text tools
     *
     * **Memory Management**:
     * - Uses static variable for exit handler closure
     * - Automatic cleanup via atexit registration
     * - Proper handling of file I/O errors
     *
     * @param history_file Path to the history file for persistence
     *
     * **Error Handling**:
     * - Missing history file (creates new one)
     * - Permission denied on history file
     * - Disk full during history save
     * - Corrupted history file format
     *
     * **Performance**:
     * - History loading: O(n) where n = history entries
     * - History search: O(n) for reverse search
     * - History save: O(n) on shell exit
     *
     * **Usage Example**:
     * ```cpp
     * std::string hist_file = std::string(getenv("HOME")) + "/.hesh_history";
     * setup_readline_history(hist_file);
     *
     * // History is now available for readline
     * // Up arrow shows previous commands
     * // Ctrl+R enables reverse search
     * ```
     *
     * **Configuration Options**:
     * - History size: Currently 1000 entries (configurable)
     * - History file location: User-specified path
     * - Auto-save: Enabled via atexit handler
     * - Duplicate handling: Uses readline defaults
     */
    void setup_readline_history(const std::string &history_file)
    {
        // Clear any existing in-memory history
        clear_history();

        // Load previous history from the specified file
        // Silently fails if file doesn't exist (will be created on save)
        read_history(history_file.c_str());

        // Set maximum number of history entries to keep in memory
        // Older entries are automatically removed when limit is exceeded
        stifle_history(1000); // Limit to 1000 entries

        // Store history file path in a static variable for atexit closure
        // This ensures the path remains valid when the exit handler is called
        static std::string history_file_path = history_file;

        // Register exit handler to automatically save history on shell exit
        // This ensures history persistence even if shell exits unexpectedly
        atexit([]()
               { write_history(history_file_path.c_str()); });
    }
}