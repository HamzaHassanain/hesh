#pragma once

#include <string>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <filesystem>

namespace hh
{

    void replace_delta_with_home_directory(std::string &arg)
    {
        const char *home = std::getenv("HOME");
        if (home == nullptr)
        {
            return; // No HOME environment variable set
        }

        std::string HOME = std::getenv("HOME");

        if (std::find(arg.begin(), arg.end(), '~') != arg.end())
        {
            arg.replace(arg.find('~'), 1, HOME);
        }
    }
    void replace_home_with_delta_directory(std::string &arg)
    {
        const char *home = std::getenv("HOME");
        if (home == nullptr)
        {
            return; // No HOME environment variable set
        }

        std::string HOME = std::getenv("HOME");

        if (arg.compare(0, HOME.length(), HOME) == 0)
        {
            arg.replace(0, HOME.length(), "~");
        }
    }

    std::string make_prompt_prefix()
    {
        std::string path = std::filesystem::current_path();
        replace_home_with_delta_directory(path);

        // ANSI color codes for agnoster-like theme
        const std::string RESET = "\001\u001b[0m\002";
        const std::string BOLD = "\001\u001b[1m\002";

        // Background colors
        const std::string BG_USER = "\001\u001b[48;5;238m\002";  // Dark gray background
        const std::string BG_PATH = "\001\u001b[48;5;24m\002";   // Dark blue background
        const std::string BG_PROMPT = "\001\u001b[48;5;22m\002"; // Dark green background

        // Foreground colors
        const std::string FG_WHITE = "\001\u001b[38;5;255m\002";  // White text
        const std::string FG_YELLOW = "\001\u001b[38;5;220m\002"; // Yellow text
        const std::string FG_GREEN = "\001\u001b[38;5;46m\002";   // Bright green text

        // Separator colors (for arrows)
        const std::string FG_USER_SEP = "\001\u001b[38;5;238m\002";  // Gray for user separator
        const std::string FG_PATH_SEP = "\001\u001b[38;5;24m\002";   // Blue for path separator
        const std::string FG_PROMPT_SEP = "\001\u001b[38;5;22m\002"; // Green for prompt separator

        // Powerline symbols (you might need to install a powerline font)
        const std::string ARROW = "\ue0b0"; //

        // User segment with background
        std::stringstream ss;
        ss << BG_USER << FG_WHITE << BOLD << " " << std::getenv("USER") << " " << RESET;

        ss << BG_PATH << FG_USER_SEP << ARROW << RESET;

        ss << BG_PATH << FG_YELLOW << BOLD << " " << path << " " << RESET;

        ss << BG_PROMPT << FG_PATH_SEP << ARROW << RESET;

        ss << BG_PROMPT << FG_GREEN << BOLD << " $ " << RESET;

        ss << FG_PROMPT_SEP << ARROW << RESET << " ";

        return ss.str();
    }

    // // Alternative version without powerline fonts (fallback)
    std::string make_prompt_prefix_simple()
    {
        std::string path = std::filesystem::current_path();
        replace_home_with_delta_directory(path);

        // ANSI color codes
        const std::string RESET = "\001\u001b[0m\002";
        const std::string BOLD = "\001\u001b[1m\002";

        // Background colors
        const std::string BG_USER = "\001\u001b[48;5;238m\002";  // Dark gray background
        const std::string BG_PATH = "\001\u001b[48;5;24m\002";   // Dark blue background
        const std::string BG_PROMPT = "\001\u001b[48;5;22m\002"; // Dark green background

        // Foreground colors
        const std::string FG_WHITE = "\001\u001b[38;5;255m\002";  // White text
        const std::string FG_YELLOW = "\001\u001b[38;5;220m\002"; // Yellow text
        const std::string FG_GREEN = "\001\u001b[38;5;46m\002";   // Bright green text

        std::stringstream ss;

        // Using regular characters as separators
        ss << BG_USER << FG_WHITE << BOLD << " " << std::getenv("USER") << " " << RESET;
        ss << BG_PATH << FG_YELLOW << BOLD << " " << path << " " << RESET;
        ss << BG_PROMPT << FG_GREEN << BOLD << " $ " << RESET << " ";

        return ss.str();
    }
}
