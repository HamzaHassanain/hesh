#pragma once

#ifndef CPP_PROJECT_SOURCE_DIR
#define CPP_PROJECT_SOURCE_DIR "."
#endif

#include <iostream>

#include "../cmds/commander.hpp"
#include "../cmds/exit.hpp"
#include "../cmds/echo.hpp"
#include "../cmds/type.hpp"
#include "../cmds/pwd.hpp"
#include "../cmds/cd.hpp"
#include "../cmds/history.hpp"
#include "style.hpp"
namespace hh
{

    const std::string config_file = std::string(HOME) + "/.shellyrec";

    std::unordered_map<std::string, std::string> config_variables;

    std::vector<std::string> get_paths();

    void load_config_file()
    {
        std::ifstream file(config_file);

        if (file.is_open())
        {
            std::string line;
            while (std::getline(file, line))
            {
                // Parse variable assignments (VAR=value)
                size_t eq_pos = line.find('=');
                if (eq_pos != std::string::npos)
                {
                    std::string var_name = line.substr(0, eq_pos);
                    std::string var_value = line.substr(eq_pos + 1);

                    replace_delta_with_home_directory(var_value);

                    config_variables[var_name] = var_value;
                }
            }
            file.close();
        }
    }

    void init_shell()
    {
        // auto flush buffer after each cout, cerr
        std::cout << std::unitbuf;
        std::cerr << std::unitbuf;

        auto paths = get_paths();
        // Register builtin commands using new cmd interface
        hh::cmder.register_cmd(std::make_shared<hh::exit_cmd>());
        hh::cmder.register_cmd(std::make_shared<hh::echo_cmd>());
        hh::cmder.register_cmd(std::make_shared<hh::type_cmd>());
        hh::cmder.register_cmd(std::make_shared<hh::pwd_cmd>());
        hh::cmder.register_cmd(std::make_shared<hh::cd_cmd>());
        hh::cmder.register_cmd(std::make_shared<hh::history_cmd>());

        for (auto &p : paths)
            hh::cmder.register_cmds(p);
    }

    std::vector<std::string> get_paths()
    {
        std::string path_var;

        for (const auto &var : config_variables)
        {
            if (var.first == "PATH")
            {
                path_var = var.second + ":";
            }
        }

        const char *system_path = std::getenv("PATH");
        if (system_path != nullptr)
        {
            path_var += std::string(system_path);
        }
        std::vector<std::string> paths;
        std::istringstream iss(path_var);
        std::string path;
        while (std::getline(iss, path, ':'))
        {
            paths.push_back(path);
        }
        return paths;
    }
}