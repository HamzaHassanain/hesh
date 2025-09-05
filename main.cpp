
/**
 * @file main.cpp
 * @brief Main entry point for the Hesh shell implementation
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the main function that initializes and runs the Hesh shell.
 * It sets up the readline library for command-line editing, manages command history,
 * and implements the main command processing loop.
 *
 * The shell provides:
 * - Interactive command-line interface with GNU Readline
 * - Command completion and history management
 * - Built-in commands and external command execution
 * - I/O redirection and piping support
 * - Customizable configuration via ~/.heshrec file
 */

#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <stack>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <cctype>

// Command management system
#include "src/cmds/commander.hpp"

// Shell initialization and utilities
#include "src/utils/init_shell.hpp"
#include "src/utils/readline_utils.hpp"
#include "src/utils/style.hpp"

// GNU Readline library for enhanced command-line editing
#include <readline/readline.h>
#include <readline/history.h>

/**
 * @brief Main entry point for the Hesh shell
 *
 * Initializes the shell environment, sets up readline functionality,
 * and enters the main command processing loop. The function handles:
 *
 * 1. Configuration file loading from ~/.heshrec
 * 2. Shell environment initialization (builtin commands, PATH scanning)
 * 3. Readline setup (completion, history, line editing)
 * 4. Main interactive loop for command processing
 *
 * @return int Exit status (never reached in normal operation)
 */
int main()
{

  // Load user configuration from ~/.heshrec file
  // This allows users to customize environment variables, PATH, etc.
  hh::load_config_file();

  // Initialize the shell environment:
  // - Register built-in commands (cd, echo, pwd, exit, type, history)
  // - Scan PATH directories for external commands
  // - Set up auto-flush for output streams
  hh::init_shell();

  // Configure GNU Readline for enhanced command-line editing
  hh::setup_readline_completion(); // Tab completion for commands
  hh::setup_readline_wrapping();   // Handle long prompts and lines

  // Setup command history management
  // Priority: environment HISTFILE > config HISTFILE > default ~/.hesh_history
  std::string fallback_history_file = std::string(hh::HOME) + "/.hesh_history";
  std::string history_file = hh::config_variables.count("HISTFILE") ? hh::config_variables["HISTFILE"] : fallback_history_file;
  std::string env_history_file = std::getenv("HISTFILE") ? std::getenv("HISTFILE") : "";

  if (!env_history_file.empty())
  {
    history_file = env_history_file;
  }
  hh::setup_readline_history(history_file);

  // Main command processing loop
  while (true)
  {

    // Generate and display the styled prompt (agnoster-inspired with powerline)
    std::string prompt = hh::make_prompt_prefix();
    const char *c_prompt = prompt.c_str();

    // Read user input with readline (supports editing, history, completion)
    std::string input = readline(c_prompt);

    // Skip empty input
    if (input.empty())
    {
      continue;
    }

    // Add command to history for future recall
    add_history(input.c_str());

    // Tokenize the input command for parsing
    auto tokens = hh::tokenize(input);

    // Look up the command in our registry (built-ins + external commands)
    if (auto cmd = hh::cmder.try_get(tokens[0]->getValue()); cmd != std::nullopt)
    {
      // Execute the found command (handles built-ins and external commands)
      cmd.value()->func(input);
      continue;
    }
    else
    {

      // Command not found - display error message
      std::cout << input << ": command not found" << std::endl;
    }
  }
}
