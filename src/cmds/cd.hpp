#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <filesystem>
#include <algorithm>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"

#include "../utils/style.hpp"

#include "cmd.hpp"

namespace hh
{

    const std::string CMD_CD = "cd";

    class cd_cmd : public cmd
    {
    public:
        cd_cmd() : cmd(CMD_CD, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_CD, "Invalid cd command. Usage: cd <directory>");

                std::string arg = args[1]->getValue();

                replace_delta_with_home_directory(arg);

                std::filesystem::current_path(arg);
            }
            catch (const hh::bad_assert &e)
            {
                *out_stream << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                *out_stream << "cd: " << args[1]->getValue() << ": No such file or directory" << std::endl;
            }
        }
    };

}