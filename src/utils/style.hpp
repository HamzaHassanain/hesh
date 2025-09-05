/**
 * @file style.hpp
 * @brief Terminal styling and prompt generation utilities
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file provides styling utilities for the Hesh shell, including path manipulation
 * functions and agnoster-inspired prompt generation with powerline symbols and colors.
 * It handles terminal escape sequences, path abbreviation, and visual prompt formatting
 * to create an attractive and informative command-line interface.
 *
 * Key features:
 * - Home directory path abbreviation (~)
 * - Agnoster-inspired prompt theme with powerline symbols
 * - Fallback simple prompt for terminals without powerline fonts
 * - ANSI color codes and terminal formatting
 * - Path display optimization for narrow terminals
 */

#pragma once

#include <string>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <filesystem>

namespace hh
{
    /**
     * @brief Replace tilde (~) with full home directory path
     *
     * Expands shell-style tilde notation to the full home directory path,
     * enabling proper path resolution for file operations and navigation.
     * This is commonly used when processing user input that contains ~ references.
     *
     * **Path Expansion Examples**:
     * - "~/Documents" → "/home/user/Documents"
     * - "~/.bashrc" → "/home/user/.bashrc"
     * - "~/bin/script" → "/home/user/bin/script"
     *
     * **Process**:
     * 1. **Environment Check**: Verify HOME environment variable exists
     * 2. **Tilde Detection**: Search for ~ character in the string
     * 3. **Path Replacement**: Replace ~ with full home directory path
     * 4. **Error Handling**: Gracefully handle missing HOME variable
     *
     * @param arg String reference to modify in-place
     *
     * **Error Handling**:
     * - Missing HOME environment variable (no modification)
     * - String without tilde character (no modification)
     * - Empty string input (safe, no operation)
     *
     * **Performance**: O(n) where n = string length
     * **Thread Safety**: Safe (read-only environment access)
     *
     * **Usage Example**:
     * ```cpp
     * std::string path = "~/Documents/file.txt";
     * replace_delta_with_home_directory(path);
     * // path is now "/home/user/Documents/file.txt"
     *
     * std::ifstream file(path);  // Can now open the file
     * ```
     *
     * **Use Cases**:
     * - Command argument processing
     * - Configuration file path resolution
     * - User input normalization
     * - File operation preparation
     */
    void replace_delta_with_home_directory(std::string &arg)
    {
        const char *home = std::getenv("HOME");
        if (home == nullptr)
        {
            return; // No HOME environment variable set
        }

        std::string HOME = std::getenv("HOME");

        // Find and replace first occurrence of ~ with full home path
        if (std::find(arg.begin(), arg.end(), '~') != arg.end())
        {
            arg.replace(arg.find('~'), 1, HOME);
        }
    }

    /**
     * @brief Replace home directory path with tilde (~) abbreviation
     *
     * Converts full home directory paths to abbreviated tilde notation for
     * more compact and user-friendly display. This is commonly used in shell
     * prompts and path displays to save screen space and improve readability.
     *
     * **Path Abbreviation Examples**:
     * - "/home/user/Documents" → "~/Documents"
     * - "/home/user/.bashrc" → "~/.bashrc"
     * - "/home/user" → "~"
     * - "/tmp/file" → "/tmp/file" (unchanged)
     *
     * **Process**:
     * 1. **Environment Check**: Verify HOME environment variable exists
     * 2. **Path Matching**: Check if path starts with home directory
     * 3. **Path Replacement**: Replace home prefix with ~ symbol
     * 4. **Preservation**: Keep non-home paths unchanged
     *
     * @param arg String reference to modify in-place
     *
     * **Error Handling**:
     * - Missing HOME environment variable (no modification)
     * - Path not in home directory (no modification)
     * - Empty string input (safe, no operation)
     *
     * **Performance**: O(n) where n = string length
     * **Thread Safety**: Safe (read-only environment access)
     *
     * **Usage Example**:
     * ```cpp
     * std::string cwd = std::filesystem::current_path();
     * replace_home_with_delta_directory(cwd);
     * // "/home/user/Projects" becomes "~/Projects"
     *
     * std::cout << "Current directory: " << cwd << std::endl;
     * ```
     *
     * **Use Cases**:
     * - Shell prompt generation
     * - Path display in file browsers
     * - Log message formatting
     * - User interface path display
     */
    void replace_home_with_delta_directory(std::string &arg)
    {
        const char *home = std::getenv("HOME");
        if (home == nullptr)
        {
            return; // No HOME environment variable set
        }

        std::string HOME = std::getenv("HOME");

        // Check if path starts with home directory and replace with ~
        if (arg.compare(0, HOME.length(), HOME) == 0)
        {
            arg.replace(0, HOME.length(), "~");
        }
    }

    /**
     * @brief Generate agnoster-inspired prompt with powerline symbols
     *
     * Creates a visually appealing shell prompt inspired by the popular agnoster
     * theme, featuring powerline symbols, multiple colored segments, and informative
     * content. The prompt displays username, current directory, and prompt symbol
     * with smooth visual transitions using Unicode powerline arrows.
     *
     * **Visual Design**:
     * ```
     * ┌─ User segment with dark gray background
     * │  ┌─ Path segment with dark blue background
     * │  │  ┌─ Prompt segment with dark green background
     * │  │  │
     * [user] [~/path] [$] _
     * ```
     *
     * **Prompt Segments**:
     * 1. **User Segment**: Shows current username with gray background
     * 2. **Path Segment**: Shows abbreviated current directory with blue background
     * 3. **Prompt Segment**: Shows $ symbol with green background
     * 4. **Powerline Arrows**: Smooth transitions between segments
     *
     * **Color Scheme**:
     * - **User**: White text on dark gray background (#238)
     * - **Path**: Yellow text on dark blue background (#24)
     * - **Prompt**: Bright green text on dark green background (#22)
     * - **Arrows**: Powerline symbols with matching colors
     *
     * **ANSI Escape Sequences**:
     * - Uses \\001 and \\002 markers for readline compatibility
     * - Prevents readline from counting escape sequences as visible characters
     * - Ensures correct cursor positioning and line editing
     *
     * **Unicode Requirements**:
     * - Requires powerline-patched font for arrow symbols
     * - Uses Unicode symbol \\ue0b0 for right-pointing arrow
     * - Falls back gracefully if font doesn't support symbols
     *
     * @return Formatted prompt string ready for use with readline
     *
     * **Performance**: O(1) string construction with fixed segments
     * **Thread Safety**: Safe (read-only operations)
     *
     * **Usage Example**:
     * ```cpp
     * std::string prompt = make_prompt_prefix();
     * char* input = readline(prompt.c_str());
     * ```
     *
     * **Dependencies**:
     * - Powerline-patched font (Fira Code, Source Code Pro, etc.)
     * - Terminal with 256-color support
     * - Unicode-capable terminal emulator
     *
     * **Customization**:
     * - Colors can be modified by changing the ANSI codes
     * - Additional segments can be added (git status, time, etc.)
     * - Arrow symbols can be replaced for different aesthetics
     */
    std::string make_prompt_prefix()
    {
        std::string path = std::filesystem::current_path();
        replace_home_with_delta_directory(path);

        // ANSI color codes for agnoster-like theme
        const std::string RESET = "\001\u001b[0m\002";
        const std::string BOLD = "\001\u001b[1m\002";

        // Background colors (256-color mode)
        const std::string BG_USER = "\001\u001b[48;5;238m\002";  // Dark gray background
        const std::string BG_PATH = "\001\u001b[48;5;24m\002";   // Dark blue background
        const std::string BG_PROMPT = "\001\u001b[48;5;22m\002"; // Dark green background

        // Foreground colors (256-color mode)
        const std::string FG_WHITE = "\001\u001b[38;5;255m\002";  // White text
        const std::string FG_YELLOW = "\001\u001b[38;5;220m\002"; // Yellow text
        const std::string FG_GREEN = "\001\u001b[38;5;46m\002";   // Bright green text

        // Separator colors (for powerline arrows)
        const std::string FG_USER_SEP = "\001\u001b[38;5;238m\002";  // Gray for user separator
        const std::string FG_PATH_SEP = "\001\u001b[38;5;24m\002";   // Blue for path separator
        const std::string FG_PROMPT_SEP = "\001\u001b[38;5;22m\002"; // Green for prompt separator

        // Powerline symbols (requires powerline-patched font)
        const std::string ARROW = "\ue0b0"; // Right-pointing arrow

        std::stringstream ss;

        // User segment with background and content
        ss << BG_USER << FG_WHITE << BOLD << " " << std::getenv("USER") << " " << RESET;

        // Arrow transition from user to path segment
        ss << BG_PATH << FG_USER_SEP << ARROW << RESET;

        // Path segment with background and abbreviated path
        ss << BG_PATH << FG_YELLOW << BOLD << " " << path << " " << RESET;

        // Arrow transition from path to prompt segment
        ss << BG_PROMPT << FG_PATH_SEP << ARROW << RESET;

        // Prompt segment with $ symbol
        ss << BG_PROMPT << FG_GREEN << BOLD << " $ " << RESET;

        // Final arrow to transition to normal text
        ss << FG_PROMPT_SEP << ARROW << RESET << " ";

        return ss.str();
    }

    /**
     * @brief Generate simple prompt without powerline symbols (fallback)
     *
     * Creates a simplified version of the agnoster prompt that doesn't require
     * powerline fonts or special Unicode symbols. This provides a clean, colored
     * prompt that works in any terminal while maintaining the multi-segment design.
     *
     * **Visual Design**:
     * ```
     * [user] [~/path] [$] _
     * ```
     *
     * **Differences from Full Prompt**:
     * - No powerline arrow symbols
     * - No smooth transitions between segments
     * - Same color scheme and segment layout
     * - Compatible with any terminal font
     *
     * **Segments**:
     * 1. **User**: Current username with gray background
     * 2. **Path**: Current directory (abbreviated) with blue background
     * 3. **Prompt**: Dollar sign with green background
     *
     * **Use Cases**:
     * - Terminals without powerline font support
     * - Minimal terminal environments
     * - Fallback when Unicode support is limited
     * - Systems with restricted font installation
     *
     * @return Simplified prompt string ready for use with readline
     *
     * **Performance**: O(1) string construction, faster than full prompt
     * **Compatibility**: Works with any terminal and font
     *
     * **Usage Example**:
     * ```cpp
     * // Use simple prompt in constrained environments
     * std::string prompt = make_prompt_prefix_simple();
     * char* input = readline(prompt.c_str());
     * ```
     *
     * **Advantages**:
     * - Universal terminal compatibility
     * - No font requirements
     * - Faster rendering
     * - Cleaner appearance in some contexts
     *
     * **Configuration**:
     * Could be selected automatically based on terminal capabilities
     * or user preference in configuration file.
     */
    std::string make_prompt_prefix_simple()
    {
        std::string path = std::filesystem::current_path();
        replace_home_with_delta_directory(path);

        // ANSI color codes (same as full prompt)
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

        // Simple segments without powerline arrows
        ss << BG_USER << FG_WHITE << BOLD << " " << std::getenv("USER") << " " << RESET;
        ss << BG_PATH << FG_YELLOW << BOLD << " " << path << " " << RESET;
        ss << BG_PROMPT << FG_GREEN << BOLD << " $ " << RESET << " ";

        return ss.str();
    }
}
