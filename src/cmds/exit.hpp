#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "cmd.hpp"

namespace hh
{

    const std::string CMD_EXIT = "exit";

    class exit_cmd : public cmd
    {
    public:
        exit_cmd() : cmd(CMD_EXIT, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_EXIT, "Invalid exit code");

                int exit_code = std::stoi(args[1]->getValue());
                std::exit(exit_code);
            }
            catch (const hh::bad_assert &e)
            {
                std::exit(0);
            }
            catch (const std::invalid_argument &e)
            {
                std::exit(1);
            }
            catch (const std::exception &e)
            {
                std::exit(1);
            }
        }
    };

}