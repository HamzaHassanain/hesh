#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>

#include "../utils/tokenize.hpp"
#include "../utils/redirect_streams.hpp"

namespace hh
{

    class cmd
    {
    protected:
        std::string name;
        std::string what;

        std::ostream *out_stream;
        std::ostream *err_stream;

        virtual void handle(std::string input)
        {
            auto args = tokenize(input);

            redirect_streams(args, out_stream, err_stream);

            // check if there is a pipe
            std::string piped_command;
            for (auto &arg : args)
            {
                if (arg->getType() == TokenType::PIPE)
                {
                    auto pipe_token = std::dynamic_pointer_cast<PipeToken>(arg);
                    piped_command = pipe_token->get_next_cmd(input);
                }
            }

            custom_handle(args, piped_command);
        }

    public:
        cmd() = default;
        cmd(const std::string &name, const std::string &what) : name(name), what(what), out_stream(&std::cout), err_stream(&std::cerr) {}

        cmd(const cmd &) = default;
        cmd &operator=(const cmd &) = default;
        cmd(cmd &&) = default;
        cmd &operator=(cmd &&) = default;

        std::string get_name() const { return name; }
        std::string get_what() const { return what; }

        virtual void func(std::string input)
        {
            this->handle(input);
        };
        virtual void custom_handle([[maybe_unused]] std::vector<std::shared_ptr<Token>> &args, [[maybe_unused]] std::string &piped_command)
        {
            *err_stream << name << ": command not implemented." << std::endl;
        };

        void execute_piped_command(const std::string &input_data, const std::string &piped_command)
        {
            // Create a pipe
            int pipefd[2];
            if (pipe(pipefd) == -1)
            {
                *err_stream << "! Error: Failed to create pipe." << std::endl;
                return;
            }

            pid_t pid = fork();
            if (pid == -1)
            {
                *err_stream << "! Error: Failed to fork process." << std::endl;
                close(pipefd[0]);
                close(pipefd[1]);
                return;
            }

            if (pid == 0)
            {
                // Child process - this will execute the piped command
                close(pipefd[1]); // Close write end

                // Redirect stdin to read from pipe
                dup2(pipefd[0], STDIN_FILENO);
                close(pipefd[0]);

                // Execute the piped command
                std::string trimmed_cmd = piped_command;
                // Remove leading whitespace
                trimmed_cmd.erase(0, trimmed_cmd.find_first_not_of(" \t\n\r\f\v"));

                execl("/bin/sh", "sh", "-c", trimmed_cmd.c_str(), (char *)NULL);

                // If we reach here, exec failed
                std::cerr << "! Error: Failed to execute piped command: " << trimmed_cmd << std::endl;
                _exit(1);
            }
            else
            {
                // Parent process - write our output to the pipe
                close(pipefd[0]); // Close read end

                // Write the input data to the pipe
                write(pipefd[1], input_data.c_str(), input_data.length());
                close(pipefd[1]); // Close write end to signal EOF

                // Wait for child process to complete
                int status;
                waitpid(pid, &status, 0);
            }
        }

        virtual ~cmd() = default;
    };
}