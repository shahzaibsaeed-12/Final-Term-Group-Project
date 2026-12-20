#pragma once
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <stack>
#include <string>
#include <vector>
using namespace std;

string toLower(string s) {
    for (char& c : s) c = tolower((unsigned char)c);
    return s;
}

string trim(string s) {
    int start = 0, end = (int)s.size() - 1;
    while (start <= end && isspace((unsigned char)s[start])) start++;
    while (end >= start && isspace((unsigned char)s[end])) end--;
    return s.substr(start, end - start + 1);
}

vector<string> split(string text, char separator) {
    vector<string> parts;
    string current = "";
    for (char c : text) {
        if (c == separator) {
            parts.push_back(current);
            current = "";
        } else {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}

bool isNumber(string s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!isdigit((unsigned char)c)) return false;
    return true;
}

string onlyDigits(string s) {
    string result = "";
    for (char c : s)
        if (isdigit((unsigned char)c)) result += c;
    return result;
}

bool contains(vector<string> list, string word) {
    for (string w : list)
        if (w == word) return true;
    return false;
}