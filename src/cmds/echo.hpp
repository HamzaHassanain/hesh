#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <fstream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"
#include "cmd.hpp"

namespace hh
{

    const std::string CMD_ECHO = "echo";

    class echo_cmd : public cmd
    {
    public:
        echo_cmd() : cmd(CMD_ECHO, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_ECHO, "Invalid echo command");
                std::stringstream ss;
                for (size_t i = 1; i < args.size(); ++i)
                {
                    if (args[i]->getType() != hh::TokenType::STRING)
                    {
                        break;
                    }
                    if (i > 1)
                        ss << " ";
                    ss << args[i]->getValue();
                }
                if (!piped_command.empty())
                {
                    // Add newline to match echo's normal behavior
                    execute_piped_command(ss.str() + "\n", piped_command);
                }
                else
                {
                    *out_stream << ss.str() << std::endl;
                }
            }
            catch (const hh::bad_assert &e)
            {
                *err_stream << "echo : " << e.what() << "." << std::endl;
            }
            catch (const std::exception &e)
            {
                *err_stream << "echo : " << e.what() << "." << std::endl;
            }
        }
    };

}
