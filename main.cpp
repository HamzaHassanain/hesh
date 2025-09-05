
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <stack>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <cctype>

// commands.hpp
#include "src/cmds/commander.hpp"

// utils
#include "src/utils/init_shell.hpp"
#include "src/utils/readline_utils.hpp"
#include "src/utils/style.hpp"

// readline
#include <readline/readline.h>
#include <readline/history.h>

int main()
{

  // Load configuration file
  hh::load_config_file();

  // Initialize shell environment
  hh::init_shell();

  // Setup readline completion
  hh::setup_readline_completion();

  // Setup readline wrapping
  hh::setup_readline_wrapping();

  // Setup readline history
  std::string fallback_history_file = std::string(hh::HOME) + "/.shelly_history";
  std::string history_file = hh::config_variables.count("HISTFILE") ? hh::config_variables["HISTFILE"] : fallback_history_file;
  std::string env_history_file = std::getenv("HISTFILE") ? std::getenv("HISTFILE") : "";

  if (!env_history_file.empty())
  {
    history_file = env_history_file;
  }
  hh::setup_readline_history(history_file);

  while (true)
  {

    std::string prompt = hh::make_prompt_prefix();
    const char *c_prompt = prompt.c_str();
    std::string input = readline(c_prompt);

    if (input.empty())
    {
      continue;
    }
    add_history(input.c_str());

    auto tokens = hh::tokenize(input);

    if (auto cmd = hh::cmder.try_get(tokens[0]->getValue()); cmd != std::nullopt)
    {
      cmd.value()->func(input);
      continue;
    }
    else
    {

      std::cout << input << ": command not found" << std::endl;
    }
  }
}
