# Hesh Shell - Complete Code Documentation

This document provides comprehensive documentation for all source files in the Hesh shell project. The documentation covers architecture, design decisions, implementation details, and usage patterns.

## 📖 Table of Contents

### 🏗️ [Architecture & Overview](#️-architecture--overview)

- [Project Structure Overview](#-project-structure-overview)
- [Architecture Overview](#️-architecture-overview)
- [Core Design Principles](#core-design-principles)
- [Data Flow](#data-flow)

### 📋 [Complete File Documentation](#-file-by-file-documentation)

#### **Core Files**

- [main.cpp - Shell Entry Point](#maincpp---shell-entry-point)
- [CMakeLists.txt - Build Configuration](#cmakeliststxt---build-configuration)
- [build.sh - Build Automation](#buildsh---build-automation)

#### **Command System** (`src/cmds/`)

- [cmd.hpp - Base Command Interface](#cmdhpp---base-command-interface)
- [commander.hpp - Command Registry](#commanderhpp---command-registry)
- [external_cmd.hpp - External Command Wrapper](#external_cmdhpp---external-command-wrapper)

#### **Built-in Commands**

- [echo.hpp - Text Output Command](#echohpp---text-output-command)
- [cd.hpp - Directory Navigation](#cdhpp---directory-navigation)
- [pwd.hpp - Working Directory Display](#pwdhpp---working-directory-display)
- [exit.hpp - Shell Termination](#exithpp---shell-termination)
- [history.hpp - Command History Management](#historyhpp---command-history-management)
- [type.hpp - Command Identification](#typehpp---command-identification)

#### **Utility System** (`src/utils/`)

- [trie.hpp - Efficient String Storage](#triehpp---efficient-string-storage)
- [tokenize.hpp - Command Parsing](#tokenizehpp---command-parsing)
- [token.hpp - Token Type System](#tokenhpp---token-type-system)
- [redirect_streams.hpp - I/O Redirection](#redirect_streamshpp---io-redirection)
- [readline_utils.hpp - GNU Readline Integration](#readline_utilshpp---gnu-readline-integration)
- [style.hpp - Prompt and Display Formatting](#stylehpp---prompt-and-display-formatting)
- [init_shell.hpp - Shell Initialization](#init_shellhpp---shell-initialization)
- [assert.hpp - Custom Assertion System](#asserthpp---custom-assertion-system)
- [except.hpp - Custom Exception Classes](#excepthpp---custom-exception-classes)

### 🔄 [System Interactions](#-system-interactions)

- [Command Execution Flow](#command-execution-flow)
- [Thread Safety](#thread-safety)
- [Memory Management](#memory-management)

### 🧪 [Testing & Performance](#-testing-and-validation)

- [Built-in Command Testing](#built-in-command-testing)
- [Performance Characteristics](#performance-characteristics)

### 🔧 [Development & Extension](#-extension-points)

- [Adding New Built-in Commands](#adding-new-built-in-commands)
- [Configuration Extensions](#configuration-extensions)
- [UI/UX Enhancements](#uiux-enhancements)

### 📊 [Performance Analysis](#-performance-considerations)

- [Optimization Strategies](#optimization-strategies)
- [Bottlenecks](#bottlenecks)
- [Profiling Points](#profiling-points)

---

## 📁 Project Structure Overview

```
Hesh/
├── main.cpp                          # Entry point and main shell loop
├── CMakeLists.txt                    # Build configuration
├── build.sh                         # Build automation script
├── README.md                        # User documentation
├── DOCUMENTATION.md                 # This file - technical documentation
└── src/
    ├── cmds/                        # Command implementations
    │   ├── cmd.hpp                  # Base command interface
    │   ├── commander.hpp            # Command registry and management
    │   ├── external_cmd.hpp         # External command wrapper
    │   ├── cd.hpp                   # Change directory built-in
    │   ├── echo.hpp                 # Echo built-in command
    │   ├── exit.hpp                 # Exit built-in command
    │   ├── history.hpp              # History management command
    │   ├── pwd.hpp                  # Print working directory
    │   └── type.hpp                 # Command type identification
    └── utils/                       # Utility libraries
        ├── assert.hpp               # Custom assertion system
        ├── except.hpp               # Custom exception classes
        ├── init_shell.hpp           # Shell initialization
        ├── readline_utils.hpp       # GNU Readline integration
        ├── redirect_streams.hpp     # I/O redirection handling
        ├── style.hpp                # Prompt styling and formatting
        ├── token.hpp                # Token types and parsing
        ├── tokenize.hpp             # Command tokenization
        └── trie.hpp                 # Trie data structure
```

## 🏗️ Architecture & Overview

### Architecture Overview

### Core Design Principles

1. **Modularity**: Clean separation between command logic, parsing, and utilities
2. **Extensibility**: Easy to add new built-in commands through inheritance
3. **Thread Safety**: Critical data structures use appropriate synchronization
4. **Memory Safety**: Modern C++ with RAII and smart pointers
5. **Performance**: Efficient data structures (Trie for command lookup)

### Data Flow

```
User Input → Tokenization → Command Lookup → Execution → Output
     ↓            ↓              ↓             ↓         ↓
 readline()  → tokenize() → cmder.try_get() → cmd.func() → streams
```

---

## 📋 File-by-File Documentation

[⬆️ Back to Table of Contents](#-table-of-contents)

### Core Files

#### `main.cpp` - Shell Entry Point

**Purpose**: Main application entry point and command processing loop

**Key Functions**:

- Shell initialization and configuration loading
- GNU Readline setup for enhanced command-line editing
- Main interactive loop for command processing
- Integration of all shell components

**Architecture Role**: Orchestrates the entire shell system

**Dependencies**: All major shell components

---

#### `CMakeLists.txt` - Build Configuration

**Purpose**: CMake build system configuration

**Key Features**:

- C++23 standard requirement
- GNU Readline library detection and linking
- Compiler flags for debugging and warnings
- Cross-platform build support

**Build Targets**: `hesh` executable

---

#### `build.sh` - Build Automation

**Purpose**: Convenient build script wrapper around CMake

**Features**:

- Clean builds with `build.sh clean`
- Parallel compilation using all CPU cores
- Immediate execution with `build.sh run`
- Error handling and user feedback

### Command System (`src/cmds/`)

[⬆️ Back to Table of Contents](#-table-of-contents)

#### `cmd.hpp` - Base Command Interface

**Purpose**: Abstract base class for all shell commands

**Key Features**:

- Virtual interface for command execution
- Stream redirection support (stdout/stderr)
- Piping functionality with process management
- Error handling framework

**Design Pattern**: Template Method pattern with virtual `custom_handle()`

**Stream Management**:

```cpp
std::ostream *out_stream;  // Configurable stdout
std::ostream *err_stream;  // Configurable stderr
```

---

#### `commander.hpp` - Command Registry

**Purpose**: Singleton command registry using Trie data structure

**Key Features**:

- Efficient command lookup O(m) where m = command name length
- Tab completion support with prefix matching
- Dynamic external command registration from PATH
- Thread-safe command registration and lookup

**Design Patterns**:

- Singleton pattern for global command registry
- Strategy pattern for different command types

**Performance**: Trie provides fast prefix-based searches for tab completion

---

#### Built-in Commands

[⬆️ Back to Table of Contents](#-table-of-contents)

##### `echo.hpp` - Text Output Command

**Functionality**:

- Multi-argument text output with space separation
- Automatic newline appending
- Full redirection and piping support
- Proper quote handling

**Usage Examples**:

```bash
echo Hello World          # Basic output
echo "Hello World" > file  # Redirection
echo Hello | grep H        # Piping
```

##### `cd.hpp` - Directory Navigation

**Functionality**:

- Absolute and relative path navigation
- Home directory expansion (`~` → `/home/user`)
- Error handling for invalid paths
- Integration with prompt system

**Path Processing**: Uses `replace_delta_with_home_directory()` for `~` expansion

##### `pwd.hpp` - Working Directory Display

**Functionality**:

- Current directory path display
- Output redirection support
- Piping compatibility
- Filesystem error handling

##### `exit.hpp` - Shell Termination

**Functionality**:

- Graceful shell termination
- Optional exit code specification
- Argument validation
- Error code standardization

**Exit Behaviors**:

- `exit` → status 0
- `exit 5` → status 5
- `exit abc` → status 1 (invalid)

##### `history.hpp` - Command History Management

**Functionality**:

- GNU Readline history integration
- Persistent history storage
- History file operations (read/write/append)
- Configurable history limits

**Operations**:

- `history` - Display all history
- `history n` - Display last n commands
- `history -r file` - Read history from file
- `history -w file` - Write history to file
- `history -a file` - Append new history

##### `type.hpp` - Command Identification

**Functionality**:

- Command type identification (built-in vs external)
- Path resolution for external commands
- Integration with command registry
- Helpful output formatting

**Output Examples**:

- `echo is a shell builtin`
- `ls is /bin/ls`
- `unknown: not found`

##### `external_cmd.hpp` - External Command Wrapper

**Purpose**: Wrapper for system executables found in PATH

**Design Decision**: Uses `std::system()` for maximum shell compatibility

- Supports all shell features (pipes, redirection, globbing)
- Handles environment variables automatically
- Familiar behavior for users

**Registration**: Automatically registered by scanning PATH directories

### Utility System (`src/utils/`)

[⬆️ Back to Table of Contents](#-table-of-contents)

#### `trie.hpp` - Efficient String Storage

**Purpose**: Thread-safe Trie data structure for command storage

**Features**:

- Generic template supporting any value type
- Thread-safe with shared_mutex (multiple readers, single writer)
- Memory-optimized with reserved capacity
- Complete operation set (insert, search, remove, prefix queries)

**Performance Characteristics**:

- Insertion: O(m) where m = key length
- Search: O(m) where m = key length
- Prefix search: O(p + k) where p = prefix length, k = results

**Shell Usage**: Command name storage and tab completion

---

#### `tokenize.hpp` - Command Parsing

**Purpose**: Advanced tokenization with quote and escape handling

**Features**:

- Single and double quote support
- Backslash escape sequences
- Proper whitespace handling
- Token type identification

**Supported Constructs**:

```bash
echo "Hello World"           # Double quotes
echo 'Hello $USER'           # Single quotes (literal)
echo Hello\ World            # Escape spaces
echo "Path: \"$HOME\""       # Escaped quotes
```

---

#### `token.hpp` - Token Type System

**Purpose**: Type-safe token representation for parsing

**Token Types**:

- `StringToken` - Regular text arguments
- `PipeToken` - Pipe operator (`|`)
- `RedirectToken` - Redirection operators
- `StdoutRedirectToken` - Stdout redirection (`>`, `>>`)
- `StderrRedirectToken` - Stderr redirection (`2>`, `2>>`)

**Design Pattern**: Polymorphic token hierarchy with virtual methods

---

#### `redirect_streams.hpp` - I/O Redirection

**Purpose**: Stream redirection based on parsed tokens

**Supported Redirections**:

- `>` and `>>` - stdout (overwrite/append)
- `2>` and `2>>` - stderr (overwrite/append)
- `&>` and `&>>` - both streams (overwrite/append)

**Implementation**: Modifies stream pointers to redirect output

---

#### `readline_utils.hpp` - GNU Readline Integration

**Purpose**: Enhanced command-line editing and completion

**Features**:

- Tab completion for commands
- Command history management
- Line editing capabilities (Emacs-style)
- Custom completion functions

**Integration**: Connects Trie-based command registry with readline completion

---

#### `style.hpp` - Prompt and Display Formatting

**Purpose**: Agnoster-inspired prompt with powerline styling

**Features**:

- Colored prompt segments (user, path, prompt)
- Home directory abbreviation (`/home/user` → `~`)
- Powerline font support for visual separators
- Fallback mode for terminals without powerline fonts

**Prompt Components**:

1. Username with dark gray background
2. Current path with blue background
3. Prompt symbol with green background
4. Powerline arrows for smooth transitions

---

#### `init_shell.hpp` - Shell Initialization

**Purpose**: Centralized shell setup and configuration

**Initialization Steps**:

1. Configuration file loading (`~/.heshrec`)
2. Built-in command registration
3. PATH scanning for external commands
4. Stream configuration (auto-flush)

**Configuration File**: Supports environment variable overrides

---

#### `assert.hpp` - Custom Assertion System

**Purpose**: Exception-based assertions for graceful error handling

**Benefits over `assert()`**:

- Non-fatal: allows shell to continue after errors
- Descriptive: provides meaningful error messages
- Catchable: integrates with try-catch error handling
- Consistent: uniform error handling across shell

---

#### `except.hpp` - Custom Exception Classes

**Purpose**: Semantic exception types for specific error conditions

**Exception Types**:

- `bad_assert` - Assertion failures (argument validation, etc.)
- `unknown_command` - Command resolution failures (future use)

## 🔄 System Interactions

[⬆️ Back to Table of Contents](#-table-of-contents)

### Command Execution Flow

1. **Input**: User types command in readline-enabled prompt
2. **Tokenization**: Input parsed into typed tokens (strings, pipes, redirections)
3. **Lookup**: Command name searched in Trie-based registry
4. **Execution**: Command object executes with parsed arguments
5. **Output**: Results written to configured streams (files or stdout/stderr)

### Thread Safety

- **Trie Operations**: Thread-safe with shared_mutex for concurrent access
- **Command Registry**: Singleton with controlled access
- **Stream Operations**: Per-command stream management

### Memory Management

- **Smart Pointers**: Extensive use of `std::unique_ptr` and `std::shared_ptr`
- **RAII**: Automatic resource cleanup for files and streams
- **Move Semantics**: Efficient object transfers where possible

## 🧪 Testing and Validation

[⬆️ Back to Table of Contents](#-table-of-contents)

### Built-in Command Testing

```bash
# Basic functionality
echo "test" | cat
pwd && ls
cd ~ && pwd

# Redirection
echo "output" > test.txt && cat test.txt
ls non_existent 2> error.log

# History
history 5
history -w backup.hist
```

### Performance Characteristics

- **Command Lookup**: O(m) average case, where m = command name length
- **Tab Completion**: O(p + k) where p = prefix length, k = matching commands
- **Memory Usage**: Linear with number of registered commands
- **Startup Time**: Dominated by PATH scanning for external commands

## 🔧 Extension Points

[⬆️ Back to Table of Contents](#-table-of-contents)

### Adding New Built-in Commands

1. Create new header file in `src/cmds/`
2. Inherit from `cmd` base class
3. Implement `custom_handle()` method
4. Register in `init_shell.hpp`

Example template:

```cpp
class my_cmd : public cmd {
public:
    my_cmd() : cmd("mycommand", "description") {}

    void custom_handle(std::vector<std::shared_ptr<Token>>& args,
                      std::string& piped_command) override {
        // Implementation here
    }
};
```

### Configuration Extensions

- Modify `~/.heshrec` file format in `init_shell.hpp`
- Add new environment variable support
- Extend PATH processing logic

### UI/UX Enhancements

- Modify prompt styling in `style.hpp`
- Add new readline features in `readline_utils.hpp`
- Enhance tab completion logic

## 📊 Performance Considerations

[⬆️ Back to Table of Contents](#-table-of-contents)

### Optimization Strategies

1. **Trie Structure**: O(m) command lookup vs O(n) linear search
2. **Memory Reservations**: Pre-allocated space for common operations
3. **Move Semantics**: Efficient object transfers
4. **Stream Caching**: Reuse file streams where possible

### Bottlenecks

1. **PATH Scanning**: Filesystem operations during initialization
2. **History Files**: I/O operations for large history files
3. **External Commands**: Process creation overhead

### Profiling Points

- Command registry initialization time
- Trie memory usage vs number of commands
- Readline response time for large histories
- External command execution latency

---

[⬆️ Back to Table of Contents](#-table-of-contents) | [🏠 Back to Top](#hesh-shell---complete-code-documentation)

---

_This documentation covers the complete Hesh shell codebase. For user-facing documentation, see README.md. For build instructions, see the build.sh script and CMakeLists.txt._
