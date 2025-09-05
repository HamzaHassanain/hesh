#pragma once

#include <string>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <fstream>
#include <memory>

namespace hh
{
    void trim(std::string &s)
    {
        // ltrim
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch)
                                        { return !std::isspace(ch); }));
        // rtrim
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch)
                             { return !std::isspace(ch); })
                    .base(),
                s.end());
    }

    bool has(const std::string &s, const std::string &sub)
    {
        return s.find(sub) != std::string::npos;
    }

    enum class TokenType
    {
        STRING,
        PIPE,
        REDIRECT,
        REDIRECT_STDOUT,
        REDIRECT_STDERR,
    };

    class Token
    {
    public:
        Token(TokenType type, std::string value)
            : type(type), value(std::move(value)) {}

        virtual ~Token() = default; // Make class polymorphic

        TokenType getType() const { return type; }
        const std::string &getValue() const { return value; }

    protected:
        TokenType type;
        std::string value;
    };

    class StringToken : public Token
    {
    public:
        StringToken(const std::string &value) : Token(TokenType::STRING, value) {}
    };

    class RedirectToken : public Token
    {
    private:
        mutable std::unique_ptr<std::ofstream> file_stream_;

    public:
        RedirectToken(const std::string &value) : Token(TokenType::REDIRECT, value) {}

        virtual std::ostream &getStream(const std::string &token)
        {
            std::string file_dir = token;
            trim(file_dir);

            if (has(getValue(), ">>"))
            {
                file_stream_ = std::make_unique<std::ofstream>(file_dir, std::ios::app);
            }
            else
            {
                file_stream_ = std::make_unique<std::ofstream>(file_dir);
            }

            if (!file_stream_->is_open())
            {
                std::cout << "! Could not open file: " << file_dir << std::endl;
                return std::cout;
            }

            return *file_stream_;
        }
    };

    class StdoutRedirectToken : public RedirectToken
    {
    public:
        StdoutRedirectToken(const std::string &value) : RedirectToken(value)
        {
            this->type = TokenType::REDIRECT_STDOUT;
        }
    };
    class StderrRedirectToken : public RedirectToken
    {
    private:
        mutable std::unique_ptr<std::ofstream> file_stream_;

    public:
        StderrRedirectToken(const std::string &value) : RedirectToken(value)
        {
            this->type = TokenType::REDIRECT_STDERR;
        }

        std::ostream &getStream(const std::string &token) override
        {
            std::string file_dir = token;
            trim(file_dir);

            if (has(getValue(), ">>"))
            {
                file_stream_ = std::make_unique<std::ofstream>(file_dir, std::ios::app);
            }
            else
            {
                file_stream_ = std::make_unique<std::ofstream>(file_dir);
            }

            if (!file_stream_->is_open())
            {
                std::cerr << "! Could not open file: " << file_dir << std::endl;
                return std::cerr;
            }

            return *file_stream_;
        }
    };

    class PipeToken : public Token
    {
    public:
        PipeToken() : Token(TokenType::PIPE, "|") {}

        std::string get_next_cmd(const std::string &input) const
        {
            size_t pipe_pos = input.find('|');
            if (pipe_pos != std::string::npos)
            {
                return input.substr(pipe_pos + 2);
            }
            return "";
        }

        ~PipeToken() override = default;
    };

    std::shared_ptr<Token> make_token(const std::string &tt)
    {

        std::string token_str = tt;
        trim(token_str);

        if (token_str == "|")
        {
            return std::make_shared<PipeToken>();
        }
        else if (token_str == ">" || token_str == "1>" || token_str == ">>" || token_str == "1>>")
        {
            return std::make_shared<StdoutRedirectToken>(token_str);
        }
        else if (token_str == "2>" || token_str == "2>>")
        {
            return std::make_shared<StderrRedirectToken>(token_str);
        }
        else if (token_str == "&>" || token_str == "&>>")
        {
            return std::make_shared<RedirectToken>(token_str);
        }

        return std::make_shared<StringToken>(token_str);
    }

} // namespace hh