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

bool readTable(string path, char separator, int columns, vector<vector<string>>& rows) {
    ifstream file(path);
    if (!file) return false;
    rows.clear();
    string line;
    getline(file, line);
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        vector<string> parts = split(line, separator);
        if ((int)parts.size() == columns) rows.push_back(parts);
    }
    return true;
}

string twoDecimals(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

string money(double value) {
    if (value == (int)value) return "Rs " + to_string((int)value);
    return "Rs " + twoDecimals(value);
}

class LinkedList {
    class Node {
    public:
        int data;
        Node* next;
        Node(int d) {
            data = d;
            next = nullptr;
        }
    };

    Node* head;
    Node* tail;
    int count;

public:
    LinkedList() {
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    ~LinkedList() {
        while (head != nullptr) {
            Node* old = head;
            head = head->next;
            delete old;
        }
    }

    void add(int value) {
        Node* node = new Node(value);
        if (tail == nullptr) head = node;
        else tail->next = node;
        tail = node;
        count++;
    }

    int size() { return count; }

    int get(int index) {
        Node* current = head;
        for (int i = 0; i < index; i++) current = current->next;
        return current->data;
    }
};