#include <iostream>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <string>
#include <cstring>
#include <signal.h>
#include <algorithm>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>

using namespace std;

#include "include/execute.h"

// -------- Built-in command declarations --------
void builtin_cd(const vector<string>& args);
void builtin_help();

// -------- Job Struct --------
struct Job {
    int id;
    pid_t pid;
    string command;
    string status; // "Running" or "Stopped"
};
vector<Job> jobs;
int jobCounter = 1;
pid_t fgPid = 0; // foreground PID

// -------- Utility Functions --------
string trim(const string &s) {
    size_t start = s.find_first_not_of(" \t");
    size_t end = s.find_last_not_of(" \t");
    return (start == string::npos) ? "" : s.substr(start, end - start + 1);
}

string stripQuotes(const string &input) {
    if ((input.front() == '"' && input.back() == '"') ||
        (input.front() == '\'' && input.back() == '\''))
        return input.substr(1, input.size() - 2);
    return input;
}

bool isNumber(const string &s) {
    if (s.empty()) return false;
    for (char c : s) if (!isdigit(c)) return false;
    return true;
}

// -------- Display Prompt --------
void displayPrompt() {
    cout << "myshell> ";
}

// -------- Parse Input --------
vector<string> parseInput(string input) {
    stringstream ss(input);
    string word;
    vector<string> tokens;

    while (ss >> word) {
        if ((word.front() == '"' && word.back() != '"') ||
            (word.front() == '\'' && word.back() != '\'')) {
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
            tokens.push_back(temp);
        } else {
            tokens.push_back(stripQuotes(word));
        }
    }

    return tokens;
}

// -------- Signal Handlers --------
void sigchldHandler(int sig) {
    int saved_errno = errno;
    pid_t pid;
    int status;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0) {
        for (auto it = jobs.begin(); it != jobs.end(); ++it) {
            if (it->pid == pid) {
                if (WIFSTOPPED(status)) {
                    it->status = "Stopped";
                    cout << "\n[" << it->id << "] Stopped - " << it->command << endl;
                } else {
                    cout << "\n[" << it->id << "] Done - " << it->command << endl;
                    it = jobs.erase(it);
                }
                break;
            }
        }
    }
    errno = saved_errno;
}

void sigintHandler(int sig) {
    if (fgPid > 0)
        kill(-fgPid, SIGINT);
}

void sigtstpHandler(int sig) {
    if (fgPid > 0)
        kill(-fgPid, SIGTSTP);
}

// -------- Handle Builtins --------
bool handleBuiltins(const vector<string>& args) {
    if (args.empty()) return true;

    if (args[0] == "exit") {
        cout << "Exiting shell...\n";
        exit(0);
    } else if (args[0] == "cd") {
        builtin_cd(args);
        return true;
    } else if (args[0] == "help") {
        builtin_help();
        return true;
    } else if (args[0] == "jobs") {
        for (const auto& job : jobs)
            cout << "[" << job.id << "] " << job.status
                 << " - PID: " << job.pid
                 << " - " << job.command << endl;
        return true;
    } else if (args[0] == "fg" || args[0] == "bg") {
        if (args.size() < 2) {
            cout << args[0] << ": usage " << args[0] << " <jobID>\n";
            return true;
        }
        if (!isNumber(args[1])) {
            cout << args[0] << ": invalid jobID\n";
            return true;
        }
        int jobId = stoi(args[1]);
        for (auto it = jobs.begin(); it != jobs.end(); ++it) {
            if (it->id == jobId) {
                kill(-it->pid, SIGCONT);   // resume job
                if (args[0] == "fg") {
                    fgPid = it->pid;
                    int status;
                    waitpid(it->pid, &status, WUNTRACED);
                    fgPid = 0;
                    if (!WIFSTOPPED(status)) jobs.erase(it);
                } else { // bg
                    it->status = "Running";
                }
                return true;
            }
        }
        cout << args[0] << ": job not found\n";
        return true;
    }

    return false;
}

// -------- Execute Background --------
void executeBackground(vector<string> args, string fullCommand) {
    args.pop_back(); // remove '&'

    vector<char*> argv;
    for (auto &arg : args) argv.push_back(&arg[0]);
    argv.push_back(nullptr);

    pid_t pid = fork();

    if (pid == 0) {
        setpgid(0, 0);
        execvp(argv[0], argv.data());
        perror("Command failed");
        exit(1);
    } else if (pid > 0) {
        cout << "[" << jobCounter << "] started PID: " << pid << endl;
        jobs.push_back({jobCounter++, pid, fullCommand, "Running"});
    } else {
        perror("Fork failed");
    }
}

// -------- Cleanup Finished Jobs --------
void cleanupJobs() {
    for (auto it = jobs.begin(); it != jobs.end();) {
        pid_t result = waitpid(it->pid, nullptr, WNOHANG);
        if (result == it->pid) {
            cout << "[" << it->id << "] Done - " << it->command << endl;
            it = jobs.erase(it);
        } else {
            ++it;
        }
    }
}

// -------- MAIN SHELL LOOP --------
int main() {
    signal(SIGCHLD, sigchldHandler);
    signal(SIGINT, sigintHandler);
    signal(SIGTSTP, sigtstpHandler);

    string input;

    while (true) {
        cleanupJobs();
        displayPrompt();
        getline(cin, input);

        input = trim(input);
        if (input.empty()) continue;

        vector<string> args = parseInput(input);
        if (handleBuiltins(args)) continue;

        bool isBackground = false;
        if (!args.empty() && args.back() == "&") {
            isBackground = true;
            args.pop_back();
        }

        // Piping
        if (input.find('|') != string::npos) {
            if (isBackground) {
                pid_t pid = fork();
                if (pid == 0) {
                    setpgid(0, 0);
                    executeWithPipes(input.substr(0, input.size() - 2));
                    exit(0);
                } else if (pid > 0) {
                    cout << "[" << jobCounter << "] started PID: " << pid << endl;
                    jobs.push_back({jobCounter++, pid, input, "Running"});
                }
            } else {
                executeWithPipes(input);
            }
            continue;
        }

        // Redirection
        if (input.find('<') != string::npos || input.find('>') != string::npos) {
            if (isBackground) {
                pid_t pid = fork();
                if (pid == 0) {
                    setpgid(0, 0);
                    executeSingleCommand(parseInput(input.substr(0, input.size() - 2)));
                    exit(0);
                } else if (pid > 0) {
                    cout << "[" << jobCounter << "] started PID: " << pid << endl;
                    jobs.push_back({jobCounter++, pid, input, "Running"});
                }
            } else {
                executeSingleCommand(parseInput(input));
            }
            continue;
        }

        // Foreground / Background process
        vector<char*> argv;
        for (auto &arg : args) argv.push_back(&arg[0]);
        argv.push_back(nullptr);

        pid_t pid = fork();

        if (pid == 0) {
            setpgid(0, 0);
            execvp(argv[0], argv.data());
            perror("Command failed");
            exit(1);
        } else if (pid > 0) {
            if (isBackground) {
                cout << "[" << jobCounter << "] started PID: " << pid << endl;
                jobs.push_back({jobCounter++, pid, input, "Running"});
            } else {
                fgPid = pid;
                int status;
                waitpid(pid, &status, WUNTRACED);
                fgPid = 0;

                // -------- ADD STOPPED JOBS --------
                if (WIFSTOPPED(status)) {
                    cout << "\n[" << jobCounter << "] Stopped - " << input << endl;
                    jobs.push_back({jobCounter++, pid, input, "Stopped"});
                }
            }
        } else {
            perror("Fork failed");
        }
    }

    return 0;
}
