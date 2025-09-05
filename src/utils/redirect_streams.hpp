#pragma once

#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include "token.hpp"

namespace hh
{
    // Redirect streams based on tokens
    void redirect_streams(const std::vector<std::shared_ptr<hh::Token>> &args,
                          std::ostream *&out_stream, std::ostream *&err_stream)
    {
        for (std::size_t i = 0; i < args.size(); i++)
        {
            if (args[i]->getType() == hh::TokenType::REDIRECT)
            {
                auto redirect_token = std::dynamic_pointer_cast<hh::RedirectToken>(args[i]);
                // redirect all
                out_stream = &redirect_token->getStream(args[i + 1]->getValue());
                err_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
            else if (args[i]->getType() == hh::TokenType::REDIRECT_STDOUT)
            {
                auto redirect_token = std::dynamic_pointer_cast<hh::StdoutRedirectToken>(args[i]);
                out_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
            else if (args[i]->getType() == hh::TokenType::REDIRECT_STDERR)
            {
                auto redirect_token = std::dynamic_pointer_cast<hh::StderrRedirectToken>(args[i]);
                err_stream = &redirect_token->getStream(args[i + 1]->getValue());
            }
        }
    }
}