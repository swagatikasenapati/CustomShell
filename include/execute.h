#ifndef EXECUTE_H
#define EXECUTE_H

#include <string>
#include <vector>
using namespace std;

vector<string> splitByPipe(const string &input);
vector<string> parseCommand(const string &cmd);
void executeSingleCommand(vector<string> args);
void executeWithPipes(const string &input);

#endif

