#include "include/execute.h"
#include <iostream>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sstream>
#include <vector>
#include <cstring>
using namespace std;

// Split command by '|'
vector<string> splitByPipe(const string &input) {
    vector<string> parts;
    stringstream ss(input);
    string segment;
    while (getline(ss, segment, '|')) {
        parts.push_back(segment);
    }
    return parts;
}

// Split command into arguments (handles quotes properly)
vector<string> parseCommand(const string &cmd) {
    stringstream ss(cmd);
    string word;
    vector<string> tokens;

    while (ss >> word) {
        // Handle quoted text
        if ((word.front() == '"' && word.back() == '"' && word.size() > 1) ||
            (word.front() == '\'' && word.back() == '\'' && word.size() > 1)) {
            word = word.substr(1, word.size() - 2);
        }
        else if (word.front() == '"' || word.front() == '\'') {
            char quote = word.front();
            string temp = word.substr(1);
            string rest;
            while (ss >> rest) {
                temp += " " + rest;
                if (!rest.empty() && rest.back() == quote) {
                    temp = temp.substr(0, temp.size() - 1);
                    break;
                }
            }
            word = temp;
        }

        tokens.push_back(word);
    }

    return tokens;
}

// Execute single command with optional redirection
void executeSingleCommand(vector<string> args) {
    int inFd = -1, outFd = -1;

    // Check for input redirection '<'
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "<" && i + 1 < args.size()) {
            inFd = open(args[i + 1].c_str(), O_RDONLY);
            if (inFd < 0) {
                perror("Input file error");
                return;
            }
            args.erase(args.begin() + i, args.begin() + i + 2);
            break;
        }
    }

    // Check for output redirection '>'
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == ">" && i + 1 < args.size()) {
            // ✅ Create file if it doesn't exist
            outFd = open(args[i + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (outFd < 0) {
                perror("Output file error");
                return;
            }
            args.erase(args.begin() + i, args.begin() + i + 2);
            break;
        }
    }

    vector<char*> argv;
    for (auto &a : args)
        argv.push_back(&a[0]);
    argv.push_back(nullptr);

    pid_t pid = fork();

    if (pid == 0) {
        // Redirect input if needed
        if (inFd != -1) {
            dup2(inFd, STDIN_FILENO);
            close(inFd);
        }

        // Redirect output if needed
        if (outFd != -1) {
            dup2(outFd, STDOUT_FILENO);
            close(outFd);
        }

        execvp(argv[0], argv.data());
        perror("Command failed");
        exit(1);
    } else if (pid > 0) {
        waitpid(pid, nullptr, 0);
    } else {
        perror("Fork failed");
    }

    if (inFd != -1) close(inFd);
    if (outFd != -1) close(outFd);
}

// Execute piped commands
void executeWithPipes(const string &input) {
    vector<string> cmds = splitByPipe(input);
    int numPipes = cmds.size() - 1;
    int pipefd[2 * numPipes];

    for (int i = 0; i < numPipes; i++) {
        if (pipe(pipefd + i * 2) == -1) {
            perror("Pipe failed");
            return;
        }
    }

    for (size_t i = 0; i < cmds.size(); i++) {
        vector<string> args = parseCommand(cmds[i]);
        vector<char*> argv;
        for (auto &a : args)
            argv.push_back(&a[0]);
        argv.push_back(nullptr);

        pid_t pid = fork();

        if (pid == 0) {
            // Redirect input from previous pipe
            if (i != 0)
                dup2(pipefd[(i - 1) * 2], STDIN_FILENO);
            // Redirect output to next pipe
            if (i != cmds.size() - 1)
                dup2(pipefd[i * 2 + 1], STDOUT_FILENO);

            for (int k = 0; k < 2 * numPipes; k++)
                close(pipefd[k]);

            execvp(argv[0], argv.data());
            perror("Command failed");
            exit(1);
        }
    }

    for (int i = 0; i < 2 * numPipes; i++)
        close(pipefd[i]);

    for (size_t i = 0; i < cmds.size(); i++)
        wait(nullptr);
}

