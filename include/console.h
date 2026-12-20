#pragma once
#include "incident.h"
#include <string>

using namespace std;

string readLine(const string& prompt, const string& def = "");
string readText(const string& prompt, int maxLen, bool required, const string& def = "");
int readInt(const string& prompt, int minVal, int maxVal, int def = -1);
string readDate(const string& prompt, const string& def);
bool isValidDate(const string& s);
Category readCategory(Category def);
Severity readSeverity(Severity def);
Status readStatus(Status def);
bool confirm(const string& question);
void waitEnter();

int u8len(const string& s);
string cell(const string& s, int width);
string lower(const string& s);
bool contains(const string& text, const string& part);
string timeNow();

void printHeader();
void printTableRow(const Incident& inc);
void printFooter(int count);
void printCard(const Incident& inc);
