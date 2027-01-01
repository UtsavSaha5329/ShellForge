# ShellForge

A custom Unix-like command-line shell implemented in C, designed to explore the fundamentals of operating systems, process management, command interpretation, and low-level system programming.

ShellForge implements its own command tokenizer, parser, and execution mechanism, supporting built-in commands, external program execution, conditional command execution, pipelines, and input/output redirection.

## Features

### 1. Command Interpretation
- Custom tokenizer for breaking command input into individual tokens.
- Support for single and double quotes to preserve grouped arguments.
- Basic escape-character handling.
- Recognition of shell operators outside quoted strings.
- Custom parser that organizes commands into a linked-list execution structure.

### 2. Built-in Commands

ShellForge currently implements the following built-in commands:

| Command | Functionality |
|---|---|
| `cd` | Change the current working directory. Supports `HOME`, directory paths, and `cd -`. |
| `exit` | Terminate the shell, optionally with an exit status. |
| `export` | Display or set environment variables. |
| `unset` | Remove environment variables. |
| `history` | Display previously entered commands. |
| `help` | Display the built-in command and external command reference. |

Built-in commands are executed directly within the shell process rather than through a separate external program.

### 3. External Command Execution

- Executes external programs using `fork()` and `execvp()`.
- Supports command arguments through an argument vector.
- Uses `waitpid()` to wait for foreground child processes.
- Retrieves process exit statuses to determine execution flow.

ShellForge can execute standard system utilities available through the system's `PATH`, such as `ls`, `cat`, `grep`, `pwd`, `mkdir`, and `wc`.

### 4. Command Operators

ShellForge supports the following command operators:

| Operator | Functionality |
|---|---|
| `;` | Execute commands sequentially. |
| `&&` | Execute the next command if the preceding command succeeds. |
| `||` | Execute the next command if the preceding command fails. |
| `|` | Pipe the output of one command into another. |
| `&` | Launch an external command without waiting for its completion. |

Conditional execution is based on the exit status returned by the preceding command.

### 5. Input and Output Redirection

ShellForge supports file descriptor redirection using `open()` and `dup2()`.

| Operator | Functionality |
|---|---|
| `<` | Redirect standard input from a file. |
| `>` | Redirect standard output to a file, overwriting its contents. |
| `>>` | Append standard output to a file. |
| `2>` | Redirect standard error to a file. |
| `2>>` | Append standard error to a file. |

Redirection is supported for both external commands and built-in commands.

### 6. Pipeline Execution

- Implements inter-process communication using `pipe()`.
- Uses `fork()` to create processes for pipeline commands.
- Uses `dup2()` to connect the standard output of one process to the standard input of another.
- Closes unused pipe file descriptors after setting up the pipeline.

The current implementation supports pipelines connecting two commands.

### 7. Environment and Command History

- Uses environment variables through `getenv()`, `setenv()`, and `unsetenv()`.
- Maintains the current and previous working directory through `PWD` and `OLDPWD`.
- Stores entered commands in `history.txt`.
- Provides a built-in `history` command to display recorded commands.

---

## Requirements

- Linux or a compatible Unix-like operating system.
- GCC or another compatible C compiler.
- Standard POSIX system interfaces.

## Compilation

Clone the repository:

```bash
git clone https://github.com/UtsavSaha5329/ShellForge.git
cd ShellForge
```

Compile the source code:

```bash
gcc shellforge.c -o shellforge
```

## Usage

Start ShellForge:

```bash
./shellforge
```

The shell displays its own command prompt:

```text
ShellForge>
```

### Example Commands

**Basic command execution**

```bash
ShellForge> pwd
ShellForge> ls -l
ShellForge> mkdir test_directory
```

**Built-in commands**

```bash
ShellForge> cd test_directory
ShellForge> export PROJECT=ShellForge
ShellForge> history
ShellForge> help
```

**Conditional execution**

```bash
ShellForge> mkdir test && cd test && pwd
ShellForge> false || echo "Command failed"
```

**Sequential execution**

```bash
ShellForge> echo FIRST ; echo SECOND ; echo THIRD
```

**Pipelines**

```bash
ShellForge> cat data.txt | wc -l
```

**Input and output redirection**

```bash
ShellForge> echo "Hello ShellForge" > output.txt
ShellForge> cat < output.txt
ShellForge> echo "Another line" >> output.txt
```

**Error redirection**

```bash
ShellForge> ls nonexistent_file 2> errors.txt
```

**Background execution**

```bash
ShellForge> sleep 5 &
```

---

## Implementation Details

ShellForge is developed in C using standard libraries and POSIX system calls.

Some of the important system interfaces used include:

| Function | Purpose |
|---|---|
| `fork()` | Create child processes. |
| `execvp()` | Execute external programs. |
| `waitpid()` | Wait for child process termination and retrieve status. |
| `pipe()` | Establish communication between processes. |
| `dup2()` | Redirect file descriptors. |
| `open()` | Open files for input and output redirection. |
| `chdir()` | Change the shell's working directory. |
| `getcwd()` | Retrieve the current working directory. |
| `setenv()` / `unsetenv()` | Manage environment variables. |
| `getline()` | Read command input dynamically. |

## Current Limitations

ShellForge is an evolving project and does not aim to provide complete Bash or POSIX shell compatibility at its current stage.

Some features that are not yet implemented include:

- Multi-stage pipelines involving more than two commands.
- Full job management using `jobs`, `fg`, and `bg`.
- Process groups and terminal control.
- Advanced signal handling.
- Environment variable expansion within command arguments.
- Command substitution and wildcard expansion.
- Shell scripting and control-flow constructs.

Background execution is currently basic and does not include a complete job-control mechanism.

## Future Development

Planned areas of development include:

- Process groups and terminal control.
- Foreground and background job management.
- Signal handling and process lifecycle management.
- Extended parsing and command interpretation.
- More advanced shell functionality.

---

## Project Status

ShellForge is an ongoing systems programming project built to develop a deeper understanding of C, Linux, operating systems, process creation, inter-process communication, and command execution.

**Repository:** https://github.com/UtsavSaha5329/ShellForge
