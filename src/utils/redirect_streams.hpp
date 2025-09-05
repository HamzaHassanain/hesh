/**
 * @file redirect_streams.hpp
 * @brief Stream redirection utility for Hesh shell commands
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file provides functionality to handle output stream redirection for
 * shell commands. It processes redirection tokens and configures appropriate
 * output streams for stdout and stderr redirection.
 *
 * Supports various redirection operators:
 * - > and >> for stdout redirection (overwrite/append)
 * - 2> and 2>> for stderr redirection (overwrite/append)
 * - &> and &>> for both stdout and stderr redirection
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include "token.hpp"

namespace hh
{
    /**
     * @brief Configure output streams based on redirection tokens
     *
     * This function processes a vector of command tokens to identify and
     * configure stream redirection. It modifies the provided output stream
     * pointers to redirect stdout and/or stderr to files as specified by
     * redirection operators in the command.
     *
     * @param args Vector of tokenized command arguments containing potential redirection tokens
     * @param out_stream Reference to stdout stream pointer (modified if stdout redirection found)
     * @param err_stream Reference to stderr stream pointer (modified if stderr redirection found)
     *
     * Supported redirection types:
     *
     * 1. **Combined redirection (REDIRECT)**: &> and &>>
     *    - Redirects both stdout and stderr to the same file
     *    - &> overwrites the file, &>> appends to the file
     *
     * 2. **Stdout redirection (REDIRECT_STDOUT)**: >, 1>, >>, 1>>
     *    - Redirects only stdout to a file
     *    - > and 1> overwrite, >> and 1>> append
     *
     * 3. **Stderr redirection (REDIRECT_STDERR)**: 2>, 2>>
     *    - Redirects only stderr to a file
     *    - 2> overwrites, 2>> appends
     *
     * Usage pattern:
     * ```cpp
     * std::ostream* out = &std::cout;
     * std::ostream* err = &std::cerr;
     * redirect_streams(tokens, out, err);
     * // Now out and err point to appropriate streams (files or original streams)
     * ```
     *
     * File handling:
     * - Files are opened through RedirectToken classes
     * - File streams are managed by the token objects
     * - Automatic cleanup when tokens go out of scope
     *
     * Error handling:
     * - File opening errors are handled by individual token classes
     * - Failed redirections fall back to standard streams
     */
    void redirect_streams(const std::vector<std::shared_ptr<hh::Token>> &args,
                          std::ostream *&out_stream, std::ostream *&err_stream)
    {
        // Iterate through all tokens to find redirection operators
        for (std::size_t i = 0; i < args.size(); i++)
        {
            if (args[i]->getType() == hh::TokenType::REDIRECT)
            {
                // Combined redirection: &> or &>> - redirect both stdout and stderr
                auto redirect_token = std::dynamic_pointer_cast<hh::RedirectToken>(args[i]);

                // Both streams point to the same file stream
                out_stream = &redirect_token->getStream(args[i + 1]->getValue());
                err_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
            else if (args[i]->getType() == hh::TokenType::REDIRECT_STDOUT)
            {
                // Stdout redirection: >, 1>, >>, or 1>>
                auto redirect_token = std::dynamic_pointer_cast<hh::StdoutRedirectToken>(args[i]);

                // Only stdout is redirected
                out_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
            else if (args[i]->getType() == hh::TokenType::REDIRECT_STDERR)
            {
                // Stderr redirection: 2> or 2>>
                auto redirect_token = std::dynamic_pointer_cast<hh::StderrRedirectToken>(args[i]);

                // Only stderr is redirected
                err_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
        }
    }
}