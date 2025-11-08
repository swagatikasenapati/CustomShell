# CAPSTONE PROJECT


## Author Details

**Name:** Swagatika Senapati
**Course:** B.Tech (4th Year) 
**Department:** Computer Science & Engineering
**Institution:** ITER, SOA
**Project Title:** Custom Linux Shell 
**Submission Date:** 08/11/2025


## OVERVIEW:

This project is a **Custom Command-Line Shell** built entirely in C++ as part of my Linux Systems Programming Capstone Project.
It mimics basic shell behavior — like executing commands, handling pipes, redirections, background jobs, and built-in commands — to give a hands-on understanding of how real shells like Bash work under the hood.

## INTRODUCTION: 

This project is something I built to really understand how a Linux shell actually works behind the scenes.
Instead of just using Bash every day, I wanted to create my own version — a small but functional shell that can handle basic commands, background jobs, signals, redirection, and even pipelines.

It started as a simple idea — “let me try to run a few Linux commands in C++” — but ended up teaching me a ton about processes, signals, and system-level programming.
Honestly, I didn’t realize how many tiny things happen every time we just type something like ls in a terminal!

## WHAT MY SHELL CAN DO:

-> It runs basic Linux commands like ls, pwd, cat, etc.
-> You can run commands in the background by adding & at the end
-> It keeps track of all background and stopped jobs — just type jobs
-> You can use fg and bg to bring jobs back and forth between foreground/background
-> It handles signals —
     * Ctrl+C stops only the running process, not the shell itself
     * Ctrl+Z pauses a process (and you can resume it later)
-> It supports input/output redirection (<, >) and piping (|).
-> I added a few built-in commands like:
     *cd – change directory
     *help – show basic instructions
     *exit – close the shell safely

So overall, it behaves like a lightweight version of Bash.

## PROJECT FILES:

I broke the code into multiple files to keep it organized:
  ├── main.cpp          # main shell loop and command input
  ├── builtins.cpp      # implementation for cd, help, exit
  ├── execute.cpp       # executes normal and piped commands
  ├── jobs.cpp          # manages job list, fg/bg, signals
  ├── include/          # header files
  └── Makefile          # to build everything easily

You can compile and run     it just by running:
 g++ main.cpp builtins.cpp execute.cpp -Iinclude -o myshell
./myshell


## SAMPLE RUN / DEMO:

Basic commands:
myshell> ls
Makefile  main.cpp  execute.cpp  builtins.cpp
myshell> pwd
/home/user/CustomShell
myshell> cd ..
myshell> help
Custom Shell Help:
Available commands:
  cd <dir> - change directory
  help - display help info
  exit - exit the shell

Few more commands can be run in the shell, shown in the attached screenshot files (saved as .png).

## HOW IT WORKS:

When I type something like ls | grep .cpp, my shell:
Reads the entire line as a string.
Splits it into commands and checks for special symbols (|, <, >, &).
Uses fork() to create child processes.
Uses execvp() to replace each child with the command that needs to run.
If there’s a pipe, I connect the output of one command to the input of another using pipe() and dup2().
If I add &, it doesn’t wait for the process — it just keeps running in the background.
And if I hit Ctrl+Z, the shell catches the signal (SIGTSTP) and updates the job list to mark it as stopped.
When I type bg or fg, it sends the right signal to continue or bring it back.


## ERROR HANDLING:

I made sure the shell doesn’t crash for invalid commands.
For Example:

myshell> cd /invalid/path
cd failed: No such file or directory

myshell> fg 99
fg: job not found

myshell> xyz
Command failed: No such file or directory


This part was actually tricky — figuring out how to catch errors and still keep the shell alive after them.


## FEATURES:
=> Execute system commands (e.g., `ls`, `cat`, `pwd`)
=> Input/Output redirection (`>`, `<`) 
=> Piping support (`|`) 
=> Background job execution (`&`) 
=> Job management (`jobs`, auto-cleanup) 
=> Built-in commands: `cd`, `help`, `exit` 
=> Clean Makefile for easy compilation



## CONCEPTS USED:
=> Process creation — fork()
=> Command execution — execvp()
=> Process synchronization — waitpid()
=> Inter-process communication — pipes
=> File descriptors — redirection and duplication
=> Signal handling — SIGINT, SIGTSTP, SIGCHLD
=> C++ string processing — tokenization and parsing


## WHAT I LEARNED: 

This project taught me so much more than I expected, how Linux manages processes using PIDs and signals.
What happens behind every fork() and execvp() call.The logic behind background jobs and how shells track them.
Handling user interrupts (Ctrl+C, Ctrl+Z) properly.
How to do piping and redirection manually using file descriptors.

At first, I thought shells were just loops that execute commands, but now I know how deep it goes — and it honestly made me respect tools like Bash even more.



## FUTURE PLANS:

This project was both fun and challenging, and I’d love to expand it further.
Some ideas for the next version:

-Add command history (using arrow keys).
-Implement auto-completion for commands.
-Support more operators like &&, ||, and parentheses.
-Improve the look of the prompt (like showing current directory).

## FINAL THOUGHTS:

Building myshell was one of the best learning experiences I’ve had.
It wasn’t just about writing C++ — it was about understanding how the system actually works when we run commands.
There were times it got frustrating (especially debugging background jobs), but watching it finally handle fg and bg correctly was really satisfying.

This project made me realize how much I enjoy working close to the operating system — and how even simple-looking tools have tons of logic behind them.