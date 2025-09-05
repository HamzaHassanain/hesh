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

    // Completion generator function
    char *command_generator(const char *text, int state)
    {
        static std::vector<std::string> matches;
        static size_t match_index = 0;

        // First call - generate all matches
        if (state == 0)
        {
            matches.clear();
            match_index = 0;

            std::string prefix(text);

            matches = hh::cmder.get_cmds_with_prefix(prefix);
        }

        // Return next match
        if (match_index < matches.size())
        {
            // readline will free this memory
            char *match = (char *)malloc(matches[match_index].length() + 1);
            strcpy(match, matches[match_index].c_str());
            match_index++;
            return match;
        }

        return nullptr; // No more matches
    }

    // Completion function
    char **shell_completion(const char *text, int start, [[maybe_unused]] int end)
    {
        char **matches = nullptr;

        // Only complete command names at the beginning of the line
        if (start == 0)
        {
            matches = rl_completion_matches(text, command_generator);
        }

        return matches;
    }

    // Initialize readline completion
    void setup_readline_completion()
    {
        // Set our completion function
        rl_attempted_completion_function = shell_completion;

        // Don't fall back to filename completion if our function returns no matches
        rl_attempted_completion_over = 1;

        // Set up other readline options
        rl_basic_word_break_characters = " \t\n\"\\'`@$><=;|&{(";
        rl_completion_append_character = ' '; // Append space after completion
    }

    void setup_readline_wrapping()
    {
        // Configure readline to handle long prompts better
        // Disable automatic line wrapping
        rl_variable_bind("horizontal-scroll-mode", "on");

        // Set a larger screen width to prevent premature wrapping
        rl_set_screen_size(24, 200); // 24 rows, 200 columns

        // Alternative: you can also set this to get terminal size automatically
        // rl_get_screen_size(nullptr, nullptr);
    }

    // setup history file
    void setup_readline_history(const std::string &history_file)
    {
        // clear the current history
        clear_history();

        // Read history from file
        read_history(history_file.c_str());

        // Set maximum history size
        stifle_history(1000); // Limit to 1000 entries

        // Store history file path in a static variable for atexit
        static std::string history_file_path = history_file;

        // Write history back to file on exit
        atexit([]()
               { write_history(history_file_path.c_str()); });
    }
}