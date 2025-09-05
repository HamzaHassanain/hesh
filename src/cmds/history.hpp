#pragma once

#include <string>
#include <functional>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <fstream>

#include "../utils/assert.hpp"
#include "../utils/tokenize.hpp"

#include "../utils/style.hpp"

#include <readline/history.h>

#include "cmd.hpp"

namespace hh
{

    const std::string CMD_HISTORY = "history";

    class history_cmd : public cmd
    {
        int last_appended_index = 0;

    public:
        history_cmd() : cmd(CMD_HISTORY, "a shell builtin") {}

        void custom_handle(std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command) override
        {
            try
            {
                hh::assert(static_cast<int>(args.size()) >= 1 && args[0]->getValue() == CMD_HISTORY, "Invalid history command. Usage: history <n>");

                // Read the history list and print it
                HIST_ENTRY **the_list = history_list();

                if (args.size() <= 2)
                {
                    int n = history_length;
                    if (args.size() == 2)
                    {
                        n = std::stoi(args[1]->getValue());
                        hh::assert(n >= 0, "Invalid number of history entries");
                    }

                    std::stringstream ss;

                    int start = (n > history_length) ? 0 : history_length - n;
                    for (int i = start; i < history_length && the_list[i] != nullptr; ++i)
                    {
                        ss << "    " << i + 1 << " " << the_list[i]->line << std::endl;
                    }
                    if (!piped_command.empty())
                    {
                        // Execute the piped command with our output as input
                        execute_piped_command(ss.str(), piped_command);
                    }
                    else
                    {
                        *out_stream << ss.str();
                    }
                }

                else if (args.size() == 3)
                {
                    std::string flag = args[1]->getValue();
                    std::string file_path = args[2]->getValue();

                    if (flag == "-r")
                    {
                        // clear the current history
                        clear_history();

                        add_history((std::string("history -r ") + file_path).c_str());
                        // read history from file
                        read_history(file_path.c_str());
                    }
                    else if (flag == "-w")
                    {
                        // write history to file
                        write_history(file_path.c_str());
                    }
                    else if (flag == "-a")
                    {
                        // append history to file
                        std::string abs_path = file_path;
                        replace_delta_with_home_directory(abs_path);

                        std::fstream file(abs_path, std::ios::app);
                        if (file.is_open())
                        {
                            for (int i = last_appended_index; i < history_length; ++i)
                            {
                                if (the_list[i] != nullptr)
                                {
                                    file << the_list[i]->line << std::endl;
                                }
                            }
                            last_appended_index = history_length;
                            file.close();
                        }
                        else
                        {
                            *out_stream << "history: " << file_path << ": No such file or directory" << std::endl;
                        }
                    }
                }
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