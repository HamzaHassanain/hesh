#pragma once

#include <vector>
#include <string>
#include <iostream>

#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{

    // Create a command that executes the file
    class external_cmd : public cmd
    {
    private:
        std::string cmd_path;

    public:
        explicit external_cmd(const std::string &name, const std::string &what, const std::string &path)
            : cmd(name, what), cmd_path(path) {}

        void custom_handle([[maybe_unused]] std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            // This function is not used for external commands
        }

        void func(std::string input) override
        {
            std::system(input.c_str());
        }
    };
}