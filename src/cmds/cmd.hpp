/**
 * @file cmd.hpp
 * @brief Base command interface and abstract class for all shell commands
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains the base cmd class which serves as the foundation for all
 * shell commands in the Hesh shell. It provides a unified interface for command
 * execution, stream redirection, piping, and error handling.
 *
 * The class implements the Template Method design pattern, where the main
 * execution flow is defined in handle() and derived classes implement
 * specific functionality in custom_handle().
 *
 * Key features:
 * - Stream redirection support (stdout/stderr)
 * - Inter-process piping with fork/exec
 * - Configurable output streams
 * - Virtual interface for command-specific logic
 * - RAII-based resource management
 */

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
    /**
     * @class cmd
     * @brief Abstract base class for all shell commands
     *
     * The cmd class provides a unified interface for executing shell commands
     * with support for I/O redirection, piping, and stream management. It uses
     * the Template Method pattern to define the execution flow while allowing
     * derived classes to implement command-specific behavior.
     *
     * **Design Pattern**: Template Method
     * - handle() defines the execution template
     * - custom_handle() is overridden by derived classes
     * - execute_piped_command() handles inter-process communication
     *
     * **Stream Management**:
     * - Configurable output streams (can be redirected to files)
     * - Separate stdout and stderr handling
     * - Automatic stream restoration after command execution
     *
     * **Process Management**:
     * - Fork/exec for piped commands
     * - Proper file descriptor management
     * - Child process synchronization
     *
     * @extends N/A (base class)
     */
    class cmd
    {
    protected:
        /// Command name (e.g., "echo", "cd", "ls")
        std::string name;

        /// Command description/type (e.g., "a shell builtin", "/bin/ls")
        std::string what;

        /// Configurable stdout stream (can be redirected to files)
        std::ostream *out_stream;

        /// Configurable stderr stream (can be redirected to files)
        std::ostream *err_stream;

        /**
         * @brief Main command execution template method
         *
         * This method implements the Template Method pattern, defining the
         * standard execution flow for all commands:
         * 1. Tokenize the input command
         * 2. Configure stream redirection
         * 3. Detect and extract piped commands
         * 4. Delegate to command-specific handler
         *
         * @param input Complete command string from user input
         *
         * **Execution Flow**:
         * 1. **Tokenization**: Parse input into typed tokens
         * 2. **Redirection**: Configure output streams based on operators
         * 3. **Pipe Detection**: Extract commands after | operator
         * 4. **Delegation**: Call custom_handle() with processed data
         */
        virtual void handle(std::string input)
        {
            // Tokenize the input command into structured tokens
            auto args = tokenize(input);

            // Configure output stream redirection based on tokens
            redirect_streams(args, out_stream, err_stream);

            // Detect and extract piped command for inter-process communication
            std::string piped_command;
            for (auto &arg : args)
            {
                if (arg->getType() == TokenType::PIPE)
                {
                    auto pipe_token = std::dynamic_pointer_cast<PipeToken>(arg);
                    piped_command = pipe_token->get_next_cmd(input);
                }
            }

            // Delegate to command-specific implementation
            custom_handle(args, piped_command);
        }

    public:
        /// Default constructor
        cmd() = default;

        /**
         * @brief Parameterized constructor
         *
         * @param name Command name identifier
         * @param what Command description or type
         */
        cmd(const std::string &name, const std::string &what)
            : name(name), what(what), out_stream(&std::cout), err_stream(&std::cerr) {}

        // Standard copy/move constructors and assignment operators
        cmd(const cmd &) = default;
        cmd &operator=(const cmd &) = default;
        cmd(cmd &&) = default;
        cmd &operator=(cmd &&) = default;

        /**
         * @brief Get command name
         * @return Command name string
         */
        std::string get_name() const { return name; }

        /**
         * @brief Get command description/type
         * @return Command description string
         */
        std::string get_what() const { return what; }

        /**
         * @brief Main command execution entry point
         *
         * This is the primary interface used by the command registry to
         * execute commands. It delegates to the handle() template method.
         *
         * @param input Complete command string from user input
         *
         * **Usage**: Called by commander when a command is executed
         */
        virtual void func(std::string input)
        {
            this->handle(input);
        }

        /**
         * @brief Command-specific implementation hook
         *
         * This pure virtual method must be implemented by derived classes
         * to provide command-specific functionality. It receives pre-processed
         * tokens and piping information.
         *
         * @param args Vector of parsed and typed tokens
         * @param piped_command Command to pipe output to (empty if no pipe)
         *
         * **Implementation Notes**:
         * - Handle command arguments from args vector
         * - Use *out_stream and *err_stream for output
         * - Call execute_piped_command() if piped_command is not empty
         * - Implement command-specific error handling
         */
        virtual void custom_handle([[maybe_unused]] std::vector<std::shared_ptr<Token>> &args,
                                   [[maybe_unused]] std::string &piped_command)
        {
            *err_stream << name << ": command not implemented." << std::endl;
        }

        /**
         * @brief Execute a piped command with inter-process communication
         *
         * This method implements piping functionality by creating a child process
         * to execute the piped command and setting up a pipe for data transfer.
         * Uses fork() and exec() for process creation and management.
         *
         * @param input_data Data to send to the piped command via stdin
         * @param piped_command Command to execute in the child process
         *
         * **Process Flow**:
         * 1. **Pipe Creation**: Create pipe file descriptors
         * 2. **Fork**: Create child process
         * 3. **Child Process**:
         *    - Redirect stdin to pipe input
         *    - Execute piped command via /bin/sh
         * 4. **Parent Process**:
         *    - Write data to pipe output
         *    - Wait for child completion
         *
         * **Error Handling**:
         * - Pipe creation failures
         * - Fork failures
         * - Child process execution failures
         * - Proper file descriptor cleanup
         *
         * **Example Usage**:
         * ```cpp
         * execute_piped_command("Hello World\n", "grep Hello");
         * ```
         */
        void execute_piped_command(const std::string &input_data, const std::string &piped_command)
        {
            // Create a pipe for inter-process communication
            int pipefd[2];
            if (pipe(pipefd) == -1)
            {
                *err_stream << "! Error: Failed to create pipe." << std::endl;
                return;
            }

            // Fork to create child process for piped command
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
                // Child process - execute the piped command
                close(pipefd[1]); // Close write end in child

                // Redirect stdin to read from pipe
                dup2(pipefd[0], STDIN_FILENO);
                close(pipefd[0]);

                // Clean up and prepare piped command
                std::string trimmed_cmd = piped_command;
                // Remove leading whitespace
                trimmed_cmd.erase(0, trimmed_cmd.find_first_not_of(" \t\n\r\f\v"));

                // Execute the piped command via system shell
                execl("/bin/sh", "sh", "-c", trimmed_cmd.c_str(), (char *)NULL);

                // If we reach here, exec failed
                std::cerr << "! Error: Failed to execute piped command: " << trimmed_cmd << std::endl;
                _exit(1);
            }
            else
            {
                // Parent process - write data to pipe
                close(pipefd[0]); // Close read end in parent

                // Write the input data to the pipe
                write(pipefd[1], input_data.c_str(), input_data.length());
                close(pipefd[1]); // Close write end to signal EOF

                // Wait for child process to complete
                int status;
                waitpid(pid, &status, 0);
            }
        }

        /// Virtual destructor for proper polymorphic cleanup
        virtual ~cmd() = default;
    };
}