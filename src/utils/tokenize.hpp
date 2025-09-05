#pragma once

#include <vector>
#include <string>
#include <memory>

#include "token.hpp"

namespace hh
{

  std::vector<std::shared_ptr<Token>> tokenize(std::string &cmd)
  {
    std::vector<std::shared_ptr<Token>> tokens;
    std::string token;

    enum class QuoteState
    {
      NONE,
      SINGLE,
      DOUBLE
    };
    QuoteState quote_state = QuoteState::NONE;

    for (size_t i = 0; i < cmd.length(); ++i)
    {
      char c = cmd[i];

      // Handle backslash escaping
      if (c == '\\')
      {
        if (quote_state == QuoteState::SINGLE)
        {
          // Inside single quotes: backslash is literal
          token += c;
        }
        else if (quote_state == QuoteState::DOUBLE)
        {
          // Inside double quotes: escape specific characters
          if (i + 1 < cmd.length())
          {
            char next = cmd[i + 1];
            if (next == '"' || next == '\\' || next == '$' || next == '`' || next == '\n')
            {
              token += next; // Add the escaped character
              ++i;           // Skip the next character
            }
            else
            {
              token += c; // Keep backslash as literal
            }
          }
          else
          {
            token += c; // Trailing backslash
          }
        }
        else
        {
          // Outside quotes: escape the next character
          if (i + 1 < cmd.length())
          {
            char next = cmd[i + 1];
            token += next; // Add the escaped character
            ++i;           // Skip the next character
          }
          else
          {
            token += c; // Trailing backslash
          }
        }
      }
      // Handle spaces (word separators)
      else if (c == ' ' && quote_state == QuoteState::NONE)
      {
        if (!token.empty())
        {
          tokens.emplace_back(make_token(token));
          token.clear();
        }
      }
      // Handle quote characters
      else if (c == '\'' && quote_state != QuoteState::DOUBLE)
      {
        if (quote_state == QuoteState::SINGLE)
        {
          quote_state = QuoteState::NONE; // End single quote
        }
        else
        {
          quote_state = QuoteState::SINGLE; // Start single quote
        }
        // Don't add the quote character to the token
      }
      else if (c == '"' && quote_state != QuoteState::SINGLE)
      {
        if (quote_state == QuoteState::DOUBLE)
        {
          quote_state = QuoteState::NONE; // End double quote
        }
        else
        {
          quote_state = QuoteState::DOUBLE; // Start double quote
        }
        // Don't add the quote character to the token
      }
      // Regular character
      else
      {
        token += c;
      }
    }

    // Add the last token if it exists
    if (!token.empty())
    {
      tokens.emplace_back(make_token(token));
    }

    return tokens;
  }
}