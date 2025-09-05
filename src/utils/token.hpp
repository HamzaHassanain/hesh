/**
 * @file token.hpp
 * @brief Token system for shell command parsing and stream redirection
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file implements a comprehensive token system for parsing shell commands,
 * handling various types of shell operators including pipes, redirections, and
 * string literals. It provides a polymorphic token hierarchy that enables
 * sophisticated command parsing and stream management.
 *
 * Key features:
 * - Polymorphic token hierarchy with inheritance
 * - Support for all major shell operators (|, >, >>, 2>, &>, etc.)
 * - Automatic file stream management for redirections
 * - Type-safe token creation and manipulation
 * - String utilities for token processing
 */

#pragma once

#include <string>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <fstream>
#include <memory>

namespace hh
{
    /**
     * @brief Remove leading and trailing whitespace from a string
     *
     * Efficiently removes whitespace characters from both ends of a string
     * in-place using standard library algorithms. This is commonly used for
     * cleaning user input and token values.
     *
     * **Whitespace Characters**:
     * - Space, tab, newline, carriage return
     * - Any character for which std::isspace returns true
     * - Locale-aware whitespace detection
     *
     * **Algorithm**:
     * 1. **Left Trim**: Remove leading whitespace using find_if
     * 2. **Right Trim**: Remove trailing whitespace using reverse iterators
     * 3. **In-place**: Modifies the original string directly
     *
     * @param s String reference to trim in-place
     *
     * **Performance**: O(n) where n = string length
     * **Thread Safety**: Safe (no shared state)
     *
     * **Usage Example**:
     * ```cpp
     * std::string input = "  hello world  \n";
     * trim(input);
     * // input is now "hello world"
     * ```
     */
    void trim(std::string &s)
    {
        // Left trim: remove leading whitespace
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch)
                                        { return !std::isspace(ch); }));
        // Right trim: remove trailing whitespace
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch)
                             { return !std::isspace(ch); })
                    .base(),
                s.end());
    }

    /**
     * @brief Check if a string contains a substring
     *
     * Simple utility function to check for substring presence without
     * needing to handle string::npos comparisons directly.
     *
     * @param s The string to search in
     * @param sub The substring to search for
     * @return true if substring is found, false otherwise
     *
     * **Performance**: O(n*m) where n = string length, m = substring length
     * **Case Sensitivity**: Exact match required
     *
     * **Usage Example**:
     * ```cpp
     * if (has(command, ">>")) {
     *     // Handle append redirection
     * }
     * ```
     */
    bool has(const std::string &s, const std::string &sub)
    {
        return s.find(sub) != std::string::npos;
    }

    /**
     * @brief Enumeration of token types in shell command parsing
     *
     * Defines the different categories of tokens that can appear in shell
     * commands, enabling type-safe token processing and specialized handling
     * for different shell operators and constructs.
     *
     * **Token Categories**:
     * - **STRING**: Regular command names, arguments, and literals
     * - **PIPE**: Pipe operator for command chaining
     * - **REDIRECT**: General redirection (both stdout and stderr)
     * - **REDIRECT_STDOUT**: Stdout-specific redirection
     * - **REDIRECT_STDERR**: Stderr-specific redirection
     */
    enum class TokenType
    {
        STRING,          ///< Regular string tokens (commands, arguments)
        PIPE,            ///< Pipe operator (|)
        REDIRECT,        ///< General redirection (&>, &>>)
        REDIRECT_STDOUT, ///< Stdout redirection (>, >>, 1>, 1>>)
        REDIRECT_STDERR, ///< Stderr redirection (2>, 2>>)
    };

    /**
     * @class Token
     * @brief Abstract base class for all shell tokens
     *
     * Provides the foundation for a polymorphic token hierarchy that can
     * represent different types of shell constructs. This design enables
     * uniform token handling while allowing specialized behavior for
     * different token types.
     *
     * **Design Patterns**:
     * - **Polymorphism**: Virtual destructor enables proper cleanup
     * - **Type Safety**: TokenType enum provides runtime type information
     * - **Value Semantics**: Immutable token values after construction
     *
     * **Inheritance Hierarchy**:
     * ```
     * Token (base)
     * ├── StringToken (commands, arguments)
     * ├── PipeToken (pipe operator)
     * └── RedirectToken (file redirections)
     *     ├── StdoutRedirectToken (stdout redirection)
     *     └── StderrRedirectToken (stderr redirection)
     * ```
     */
    class Token
    {
    public:
        /**
         * @brief Construct a token with specified type and value
         *
         * @param type The type of token being created
         * @param value The string value associated with this token
         */
        Token(TokenType type, std::string value)
            : type(type), value(std::move(value)) {}

        /**
         * @brief Virtual destructor for proper polymorphic cleanup
         *
         * Ensures derived classes are properly destroyed when accessed
         * through base class pointers or references.
         */
        virtual ~Token() = default;

        /**
         * @brief Get the type of this token
         * @return TokenType enumeration value
         */
        TokenType getType() const { return type; }

        /**
         * @brief Get the string value of this token
         * @return Const reference to the token's string value
         */
        const std::string &getValue() const { return value; }

    protected:
        TokenType type;    ///< Type classification of this token
        std::string value; ///< String content of this token
    };

    /**
     * @class StringToken
     * @brief Token representing regular strings (commands, arguments, filenames)
     *
     * Represents the most common type of shell token: regular string values
     * that don't have special shell meaning. This includes command names,
     * arguments, filenames, and literal text.
     *
     * **Use Cases**:
     * - Command names: "echo", "ls", "grep"
     * - Arguments: "-la", "file.txt", "hello world"
     * - Filenames: "output.txt", "/path/to/file"
     * - Literal strings: "Hello World"
     */
    class StringToken : public Token
    {
    public:
        /**
         * @brief Construct a string token
         * @param value The string content of this token
         */
        StringToken(const std::string &value) : Token(TokenType::STRING, value) {}
    };

    /**
     * @class RedirectToken
     * @brief Base class for file redirection tokens
     *
     * Handles file redirection operations by managing output streams and
     * file operations. Supports both overwrite and append modes based on
     * the redirection operator used.
     *
     * **Redirection Types Supported**:
     * - **>**: Overwrite redirection
     * - **>>**: Append redirection
     * - **&>**: Both stdout and stderr redirection
     * - **&>>**: Both stdout and stderr append redirection
     *
     * **File Management**:
     * - Automatic file stream creation and management
     * - Error handling for file access issues
     * - Support for both overwrite and append modes
     * - Proper stream cleanup via RAII
     */
    class RedirectToken : public Token
    {
    private:
        /// Managed file stream for redirection output
        mutable std::unique_ptr<std::ofstream> file_stream_;

    public:
        /**
         * @brief Construct a redirection token
         * @param value The redirection operator string (>, >>, &>, &>>)
         */
        RedirectToken(const std::string &value) : Token(TokenType::REDIRECT, value) {}

        /**
         * @brief Get output stream for redirection target
         *
         * Creates and manages a file output stream for the redirection target.
         * Handles both overwrite and append modes based on the redirection
         * operator. Provides error handling for file access issues.
         *
         * @param token The target filename for redirection
         * @return Reference to output stream (file stream or cout on error)
         *
         * **File Modes**:
         * - Regular redirection (>): Overwrite mode
         * - Append redirection (>>): Append mode
         *
         * **Error Handling**:
         * - Returns std::cout if file cannot be opened
         * - Prints error message to stdout
         * - Graceful degradation rather than throwing exceptions
         *
         * **Usage Example**:
         * ```cpp
         * RedirectToken redirect(">");
         * std::ostream& out = redirect.getStream("output.txt");
         * out << "Hello World" << std::endl;
         * ```
         */
        virtual std::ostream &getStream(const std::string &token)
        {
            std::string file_dir = token;
            trim(file_dir);

            // Choose file mode based on redirection operator
            if (has(getValue(), ">>"))
            {
                // Append mode for >> operators
                file_stream_ = std::make_unique<std::ofstream>(file_dir, std::ios::app);
            }
            else
            {
                // Overwrite mode for > operators
                file_stream_ = std::make_unique<std::ofstream>(file_dir);
            }

            // Handle file access errors gracefully
            if (!file_stream_->is_open())
            {
                std::cout << "! Could not open file: " << file_dir << std::endl;
                return std::cout;
            }

            return *file_stream_;
        }
    };

    /**
     * @class StdoutRedirectToken
     * @brief Token for stdout-specific redirection operations
     *
     * Specializes RedirectToken for stdout redirection, handling operators
     * like >, >>, 1>, and 1>>. Inherits file management capabilities while
     * providing stdout-specific type identification.
     *
     * **Operators Handled**:
     * - **>**: Redirect stdout, overwrite
     * - **>>**: Redirect stdout, append
     * - **1>**: Explicit stdout redirect, overwrite
     * - **1>>**: Explicit stdout redirect, append
     */
    class StdoutRedirectToken : public RedirectToken
    {
    public:
        /**
         * @brief Construct a stdout redirection token
         * @param value The stdout redirection operator
         */
        StdoutRedirectToken(const std::string &value) : RedirectToken(value)
        {
            this->type = TokenType::REDIRECT_STDOUT;
        }
    };

    /**
     * @class StderrRedirectToken
     * @brief Token for stderr-specific redirection operations
     *
     * Handles stderr redirection with specialized error handling and stream
     * management. Provides stderr-specific redirection capabilities while
     * maintaining the same file management interface.
     *
     * **Operators Handled**:
     * - **2>**: Redirect stderr, overwrite
     * - **2>>**: Redirect stderr, append
     *
     * **Error Handling**:
     * - Uses std::cerr for error messages (appropriate for stderr context)
     * - Returns std::cerr on file access failures
     * - Maintains stderr semantics throughout
     */
    class StderrRedirectToken : public RedirectToken
    {
    private:
        /// Stderr-specific file stream management
        mutable std::unique_ptr<std::ofstream> file_stream_;

    public:
        /**
         * @brief Construct a stderr redirection token
         * @param value The stderr redirection operator
         */
        StderrRedirectToken(const std::string &value) : RedirectToken(value)
        {
            this->type = TokenType::REDIRECT_STDERR;
        }

        /**
         * @brief Get output stream for stderr redirection
         *
         * Provides stderr-specific stream management with appropriate error
         * handling using std::cerr for error messages.
         *
         * @param token The target filename for stderr redirection
         * @return Reference to output stream (file stream or cerr on error)
         */
        std::ostream &getStream(const std::string &token) override
        {
            std::string file_dir = token;
            trim(file_dir);

            // Choose file mode based on redirection operator
            if (has(getValue(), ">>"))
            {
                // Append mode for 2>> operator
                file_stream_ = std::make_unique<std::ofstream>(file_dir, std::ios::app);
            }
            else
            {
                // Overwrite mode for 2> operator
                file_stream_ = std::make_unique<std::ofstream>(file_dir);
            }

            // Handle file access errors with stderr semantics
            if (!file_stream_->is_open())
            {
                std::cerr << "! Could not open file: " << file_dir << std::endl;
                return std::cerr;
            }

            return *file_stream_;
        }
    };

    /**
     * @class PipeToken
     * @brief Token representing pipe operations for command chaining
     *
     * Handles pipe operators that connect the output of one command to the
     * input of another. Provides utilities for parsing command chains and
     * extracting subsequent commands in a pipeline.
     *
     * **Pipe Operations**:
     * - Command chaining: cmd1 | cmd2 | cmd3
     * - Stream redirection between processes
     * - Pipeline parsing and command extraction
     */
    class PipeToken : public Token
    {
    public:
        /**
         * @brief Construct a pipe token
         *
         * Creates a pipe token with the standard "|" value and PIPE type.
         */
        PipeToken() : Token(TokenType::PIPE, "|") {}

        /**
         * @brief Extract the next command from a pipe chain
         *
         * Parses a command string to find and extract the command that
         * follows the pipe operator, enabling pipeline processing.
         *
         * @param input The full command string containing pipe
         * @return The command string after the pipe operator
         *
         * **Example**:
         * ```cpp
         * PipeToken pipe;
         * std::string next = pipe.get_next_cmd("ls -la | grep txt");
         * // next = "grep txt"
         * ```
         */
        std::string get_next_cmd(const std::string &input) const
        {
            size_t pipe_pos = input.find('|');
            if (pipe_pos != std::string::npos)
            {
                return input.substr(pipe_pos + 2); // Skip "| "
            }
            return "";
        }

        /**
         * @brief Virtual destructor for proper cleanup
         */
        ~PipeToken() override = default;
    };

    /**
     * @brief Factory function for creating appropriate token objects
     *
     * Analyzes a token string and creates the appropriate specialized token
     * object based on the content. This provides a centralized way to create
     * tokens with proper type classification and specialization.
     *
     * **Token Recognition Rules**:
     * - **"|"**: Creates PipeToken
     * - **">", "1>", ">>", "1>>"**: Creates StdoutRedirectToken
     * - **"2>", "2>>"**: Creates StderrRedirectToken
     * - **"&>", "&>>"**: Creates RedirectToken (both streams)
     * - **Everything else**: Creates StringToken
     *
     * @param tt The token string to analyze and convert
     * @return Shared pointer to appropriate token object
     *
     * **Design Benefits**:
     * - **Type Safety**: Automatic creation of correct token types
     * - **Extensibility**: Easy to add new token types
     * - **Centralization**: Single point for token creation logic
     * - **Memory Management**: Returns smart pointer for safe management
     *
     * **Performance**: O(1) string comparison operations
     *
     * **Usage Example**:
     * ```cpp
     * auto token = make_token(">");
     * if (token->getType() == TokenType::REDIRECT_STDOUT) {
     *     auto redirect = std::dynamic_pointer_cast<StdoutRedirectToken>(token);
     *     // Use stdout redirection functionality
     * }
     * ```
     */
    std::shared_ptr<Token> make_token(const std::string &tt)
    {
        std::string token_str = tt;
        trim(token_str);

        // Pipe operator
        if (token_str == "|")
        {
            return std::make_shared<PipeToken>();
        }
        // Stdout redirection operators
        else if (token_str == ">" || token_str == "1>" || token_str == ">>" || token_str == "1>>")
        {
            return std::make_shared<StdoutRedirectToken>(token_str);
        }
        // Stderr redirection operators
        else if (token_str == "2>" || token_str == "2>>")
        {
            return std::make_shared<StderrRedirectToken>(token_str);
        }
        // Combined stdout/stderr redirection operators
        else if (token_str == "&>" || token_str == "&>>")
        {
            return std::make_shared<RedirectToken>(token_str);
        }

        // Default to string token for everything else
        return std::make_shared<StringToken>(token_str);
    }

} // namespace hh