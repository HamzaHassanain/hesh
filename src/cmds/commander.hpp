#pragma once

#include <unordered_map>
#include <functional>
#include <vector>
#include <string>
#include <utility>
#include <optional>
#include <filesystem>
#include <iostream>

#include "../utils/except.hpp"
#include "../utils/trie.hpp"
#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"

#include "cmd.hpp"
#include "external_cmd.hpp"

namespace hh
{
    const char *HOME = std::getenv("HOME");

    class commander
    {
    private:
        Trie<std::shared_ptr<cmd>> cmds_trie;

        // Private constructor to prevent direct instantiation
        commander() = default;

        // Delete copy constructor and assignment operator
        commander(const commander &) = delete;
        commander &operator=(const commander &) = delete;

        // Delete move constructor and assignment operator
        commander(commander &&) = delete;
        commander &operator=(commander &&) = delete;

    public:
        // Static method to get the singleton instance
        static commander &getInstance()
        {
            static commander instance; // Guaranteed to be destroyed and instantiated on first use
            return instance;
        }

        std::optional<std::shared_ptr<cmd>> try_get(const std::string &cmd)
        {
            return cmds_trie.search(cmd);
        }

        std::vector<std::string> get_cmds_with_prefix(const std::string &prefix)
        {
            return cmds_trie.get_keys_with_prefix(prefix);
        }

        void register_cmd(std::shared_ptr<cmd> command)
        {
            cmds_trie.insert(command->get_name(), command);
        }

        // Register commands found in the specified path
        void register_cmds(const std::string &path)
        {
            try
            {
                // iterate over all the files in the directory
                for (const auto &entry : std::filesystem::directory_iterator(path))
                {
                    bool is_exec = (entry.status().permissions() & std::filesystem::perms::owner_exec) != std::filesystem::perms::none;
                    if (entry.is_regular_file() && is_exec)
                    {
                        std::string cmd_name = entry.path().filename().string();
                        std::string cmd_path = entry.path().string();

                        // Register the external command
                        register_cmd(std::make_shared<external_cmd>(cmd_name, cmd_path, cmd_path));
                    }
                }
            }
            catch (const std::filesystem::filesystem_error &e)
            {
                // std::cerr << "! Filesystem error: " << e.what() << std::endl;
            }
            catch (const std::exception &e)
            {
                // std::cerr << "! Exception: " << e.what() << std::endl;
            }
        }

        // Destructor
        ~commander() = default;
    };

    commander &cmder = commander::getInstance();
};