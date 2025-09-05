#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <filesystem>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{

    const std::string CMD_PWD = "pwd";

    class pwd_cmd : public cmd
    {
    public:
        pwd_cmd() : cmd(CMD_PWD, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_PWD, "Invalid pwd command. Usage: pwd");

                std::string current_path = std::filesystem::current_path();

                // If there's a piped command, we need to handle it differently
                if (!piped_command.empty())
                {
                    // Execute the piped command with our output as input
                    execute_piped_command(current_path, piped_command);
                }
                else
                {
                    // No pipe, just output normally
                    *out_stream << current_path << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                *err_stream << "! Bad assertion: " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                *err_stream << "! Error: " << e.what() << "." << std::endl;
            }
        }

    private:
    };

}