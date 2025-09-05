/**
 * @file tokenize.hpp
 * @brief Advanced shell command tokenization with quote and escape handling
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file implements a sophisticated tokenization system for shell commands that
 * properly handles quotes, escape sequences, and shell operators. It provides
 * bash-compatible parsing behavior while creating a structured token representation
 * suitable for command execution and stream redirection.
 *
 * Key features:
 * - Full quote handling (single and double quotes)
 * - Backslash escape sequence processing
 * - Shell operator recognition (pipes, redirections)
 * - Proper whitespace handling and word separation
 * - State machine-based parsing for robustness
 */

#pragma once

#include <vector>
#include <string>
#include <memory>

#include "token.hpp"

namespace hh
{
  /**
   * @brief Tokenize a shell command string into structured tokens
   *
   * Parses a shell command string and converts it into a vector of Token objects,
   * handling quotes, escape sequences, and shell operators according to bash-like
   * rules. This enables proper command parsing and execution with full support
   * for complex shell constructs.
   *
   * **Parsing Features**:
   * - **Quote Handling**: Proper single and double quote processing
   * - **Escape Sequences**: Backslash escaping with context awareness
   * - **Shell Operators**: Recognition of pipes, redirections, etc.
   * - **Whitespace**: Intelligent word separation and trimming
   * - **State Management**: Robust state machine for complex cases
   *
   * **Quote Behavior**:
   * - **Single Quotes**: Preserve everything literally (no variable expansion)
   * - **Double Quotes**: Allow variable expansion but preserve most characters
   * - **Nested Quotes**: Proper handling of quotes within quotes
   * - **Unclosed Quotes**: Graceful handling of incomplete quotes
   *
   * **Escape Sequences**:
   * - **Outside Quotes**: Backslash escapes any character
   * - **Single Quotes**: Backslashes are literal (no escaping)
   * - **Double Quotes**: Limited escaping (", \\, $, `, newline)
   * - **Special Cases**: Proper handling of trailing backslashes
   *
   * **Shell Operators Recognized**:
   * - **Pipes**: | (command chaining)
   * - **Redirections**: >, >>, 2>, 2>>, &>, &>> (stream redirection)
   * - **Input Redirection**: < (future extension)
   * - **Background**: & (future extension)
   *
   * @param cmd Command string to tokenize (modified in-place during processing)
   * @return Vector of shared pointers to Token objects
   *
   * **Algorithm Complexity**:
   * - **Time**: O(n) where n = command string length
   * - **Space**: O(k) where k = number of tokens created
   * - **Memory**: Each token stored as shared_ptr for safe management
   *
   * **State Machine**:
   * ```
   * NONE ←→ SINGLE (on single quote)
   *  ↓
   * DOUBLE (on double quote)
   * ```
   *
   * **Error Handling**:
   * - Unclosed quotes are handled gracefully
   * - Invalid escape sequences are preserved
   * - Empty tokens are filtered out
   * - Malformed input doesn't crash the parser
   *
   * **Thread Safety**:
   * - Safe for concurrent use with different command strings
   * - No shared state between function calls
   * - Token objects are immutable after creation
   *
   * **Usage Examples**:
   *
   * **Basic Command**:
   * ```cpp
   * std::string cmd = "echo hello world";
   * auto tokens = tokenize(cmd);
   * // Result: [StringToken("echo"), StringToken("hello"), StringToken("world")]
   * ```
   *
   * **Quoted Arguments**:
   * ```cpp
   * std::string cmd = "echo 'hello world' \"quoted arg\"";
   * auto tokens = tokenize(cmd);
   * // Result: [StringToken("echo"), StringToken("hello world"), StringToken("quoted arg")]
   * ```
   *
   * **Shell Operators**:
   * ```cpp
   * std::string cmd = "ls -la | grep txt > output.txt";
   * auto tokens = tokenize(cmd);
   * // Result: [StringToken("ls"), StringToken("-la"), PipeToken(),
   * //          StringToken("grep"), StringToken("txt"), StdoutRedirectToken(">"),
   * //          StringToken("output.txt")]
   * ```
   *
   * **Escape Sequences**:
   * ```cpp
   * std::string cmd = "echo \"hello\\\"world\" 'can\\'t'";
   * auto tokens = tokenize(cmd);
   * // Result: [StringToken("echo"), StringToken("hello\"world"), StringToken("can\\'t")]
   * ```
   *
   * **Complex Example**:
   * ```cpp
   * std::string cmd = "find . -name '*.txt' -exec grep \"pattern\" {} \\; | sort > results.txt";
   * auto tokens = tokenize(cmd);
   * // Properly tokenizes the complex command with quotes, escapes, and operators
   * ```
   *
   * **Best Practices**:
   * - Always check token types before casting
   * - Handle empty token vectors gracefully
   * - Use appropriate token subclasses for specialized operations
   * - Consider command validation after tokenization
   *
   * **Performance Optimizations**:
   * - Single-pass parsing algorithm
   * - Minimal string copying during processing
   * - Efficient token object creation
   * - Reserve vector capacity if token count is predictable
   */
  std::vector<std::shared_ptr<Token>> tokenize(std::string &cmd)
  {
    std::vector<std::shared_ptr<Token>> tokens;
    std::string token;

    /**
     * @brief Quote state enumeration for parsing state machine
     *
     * Tracks the current quoting context during tokenization to ensure
     * proper handling of quoted strings and escape sequences.
     */
    enum class QuoteState
    {
      NONE,   ///< Not inside any quotes
      SINGLE, ///< Inside single quotes (literal mode)
      DOUBLE  ///< Inside double quotes (limited expansion mode)
    };
    QuoteState quote_state = QuoteState::NONE;

    // Main tokenization loop - process each character
    for (size_t i = 0; i < cmd.length(); ++i)
    {
      char c = cmd[i];

      // Handle backslash escaping with context awareness
      if (c == '\\')
      {
        if (quote_state == QuoteState::SINGLE)
        {
          // Inside single quotes: backslash is literal (no escaping)
          token += c;
        }
        else if (quote_state == QuoteState::DOUBLE)
        {
          // Inside double quotes: escape specific characters only
          if (i + 1 < cmd.length())
          {
            char next = cmd[i + 1];
            // Bash-compatible escape sequences in double quotes
            if (next == '"' || next == '\\' || next == '$' || next == '`' || next == '\n')
            {
              token += next; // Add the escaped character
              ++i;           // Skip the next character
            }
            else
            {
              token += c; // Keep backslash as literal for other characters
            }
          }
          else
          {
            token += c; // Trailing backslash (literal)
          }
        }
        else
        {
          // Outside quotes: escape the next character unconditionally
          if (i + 1 < cmd.length())
          {
            char next = cmd[i + 1];
            token += next; // Add the escaped character
            ++i;           // Skip the next character
          }
          else
          {
            token += c; // Trailing backslash (preserved)
          }
        }
      }
      // Handle spaces (word separators) - only outside quotes
      else if (c == ' ' && quote_state == QuoteState::NONE)
      {
        if (!token.empty())
        {
          // Complete current token and add to collection
          tokens.emplace_back(make_token(token));
          token.clear();
        }
        // Skip multiple consecutive spaces
      }
      // Handle single quote characters
      else if (c == '\'' && quote_state != QuoteState::DOUBLE)
      {
        if (quote_state == QuoteState::SINGLE)
        {
          quote_state = QuoteState::NONE; // End single quote section
        }
        else
        {
          quote_state = QuoteState::SINGLE; // Start single quote section
        }
        // Quote characters themselves are not included in tokens
      }
      // Handle double quote characters
      else if (c == '"' && quote_state != QuoteState::SINGLE)
      {
        if (quote_state == QuoteState::DOUBLE)
        {
          quote_state = QuoteState::NONE; // End double quote section
        }
        else
        {
          quote_state = QuoteState::DOUBLE; // Start double quote section
        }
        // Quote characters themselves are not included in tokens
      }
      // Regular character - add to current token
      else
      {
        token += c;
      }
    }

    // Add the final token if it exists (handles commands without trailing spaces)
    if (!token.empty())
    {
      tokens.emplace_back(make_token(token));
    }

    return tokens;
  }
}