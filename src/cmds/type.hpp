#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{

    const std::string CMD_TYPE = "type";

    class type_cmd : public cmd
    {
    public:
        type_cmd() : cmd(CMD_TYPE, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) == 2 && args[0]->getValue() == CMD_TYPE, "Invalid type command. Usage: type <command>");

                std::string cmd_name = args[1]->getValue();

                std::stringstream ss;

                if (auto it = cmder.try_get(cmd_name); it)
                {
                    ss << cmd_name << " is " << it.value()->get_what();
                }
                else
                {
                    ss << cmd_name << ": not found";
                }

                if (!piped_command.empty())
                {
                    // Execute the piped command with our output as input
                    execute_piped_command(ss.str(), piped_command);
                }
                else
                {
                    *out_stream << ss.str() << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                *err_stream << "type: " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                *err_stream << "type: " << e.what() << "." << std::endl;
            }
        }
    };

}
