#include <iostream>
#include <unistd.h>
#include <string>
#include <vector>
using namespace std;

void builtin_cd(const vector<string>& args) {
    if (args.size() < 2) {
        cerr << "Usage: cd <directory>\n";
        return;
    }
    if (chdir(args[1].c_str()) != 0) {
        perror("cd failed");
    }
}

void builtin_help() {
    cout << "Custom Shell Help:\n";
    cout << "Available commands:\n";
    cout << "  cd <dir>   - change directory\n";
    cout << "  help       - display help info\n";
    cout << "  exit       - exit the shell\n";
    cout << "All other Linux commands are supported (via execvp)\n";
}
