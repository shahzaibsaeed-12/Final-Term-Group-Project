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

class HashTable {
    class Entry {
    public:
        string key;
        LinkedList list;
        Entry* next;
        Entry(string k, Entry* n) {
            key = k;
            next = n;
        }
    };

    static const int SIZE = 211;
    Entry* buckets[SIZE];

    int hashOf(string key) {
        int h = 0;
        for (char c : key) h = (h * 31 + (unsigned char)c) % SIZE;
        return h;
    }

public:
    HashTable() {
        for (int i = 0; i < SIZE; i++) buckets[i] = nullptr;
    }

    ~HashTable() {
        for (int i = 0; i < SIZE; i++) {
            while (buckets[i] != nullptr) {
                Entry* old = buckets[i];
                buckets[i] = old->next;
                delete old;
            }
        }
    }

    LinkedList* find(string key) {
        for (Entry* e = buckets[hashOf(key)]; e != nullptr; e = e->next)
            if (e->key == key) return &e->list;
        return nullptr;
    }

    void add(string key, int value) {
        LinkedList* list = find(key);
        if (list == nullptr) {
            int b = hashOf(key);
            buckets[b] = new Entry(key, buckets[b]);
            list = &buckets[b]->list;
        }
        list->add(value);
    }
};

class MaxHeap {
    vector<double> scores;
    vector<int> items;

    void swapNodes(int a, int b) {
        swap(scores[a], scores[b]);
        swap(items[a], items[b]);
    }

public:
    bool empty() { return scores.empty(); }

    void insert(double score, int item) {
        scores.push_back(score);
        items.push_back(item);
        int i = (int)scores.size() - 1;
        while (i > 0 && scores[(i - 1) / 2] < scores[i]) {
            swapNodes(i, (i - 1) / 2);
            i = (i - 1) / 2;
        }
    }

    int extractMax() {
        int top = items[0];
        scores[0] = scores.back();
        items[0] = items.back();
        scores.pop_back();
        items.pop_back();
        int n = (int)scores.size(), i = 0;
        while (true) {
            int left = 2 * i + 1, right = 2 * i + 2, biggest = i;
            if (left < n && scores[left] > scores[biggest]) biggest = left;
            if (right < n && scores[right] > scores[biggest]) biggest = right;
            if (biggest == i) break;
            swapNodes(i, biggest);
            i = biggest;
        }
        return top;
    }
};

class WordTree {
    class Node {
    public:
        Node* child[26];
        int value;
        Node() {
            for (int i = 0; i < 26; i++) child[i] = nullptr;
            value = -1;
        }
    };

    Node* root;

    void destroy(Node* node) {
        if (node == nullptr) return;
        for (int i = 0; i < 26; i++) destroy(node->child[i]);
        delete node;
    }

public:
    WordTree() { root = new Node(); }
    ~WordTree() { destroy(root); }

    void insert(string word, int value) {
        Node* current = root;
        for (char c : word) {
            int letter = c - 'a';
            if (letter < 0 || letter > 25) return;
            if (current->child[letter] == nullptr) current->child[letter] = new Node();
            current = current->child[letter];
        }
        current->value = value;
    }

    int find(string word) {
        Node* current = root;
        for (char c : word) {
            int letter = c - 'a';
            if (letter < 0 || letter > 25 || current->child[letter] == nullptr) return -1;
            current = current->child[letter];
        }
        return current->value;
    }
};

class AVLTree {
    class Node {
    public:
        long long key;
        int value, height;
        Node* left;
        Node* right;
        Node(long long k, int v) {
            key = k;
            value = v;
            height = 1;
            left = nullptr;
            right = nullptr;
        }
    };

    Node* root;

    int heightOf(Node* node) { return node == nullptr ? 0 : node->height; }

    void updateHeight(Node* node) { node->height = 1 + max(heightOf(node->left), heightOf(node->right)); }

    Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    Node* balance(Node* node) {
        updateHeight(node);
        int difference = heightOf(node->left) - heightOf(node->right);
        if (difference > 1) {
            if (heightOf(node->left->left) < heightOf(node->left->right)) node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (difference < -1) {
            if (heightOf(node->right->right) < heightOf(node->right->left)) node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    Node* insertNode(Node* node, long long key, int value) {
        if (node == nullptr) return new Node(key, value);
        if (key < node->key) node->left = insertNode(node->left, key, value);
        else if (key > node->key) node->right = insertNode(node->right, key, value);
        else return node;
        return balance(node);
    }

    Node* removeNode(Node* node, long long key) {
        if (node == nullptr) return nullptr;
        if (key < node->key) node->left = removeNode(node->left, key);
        else if (key > node->key) node->right = removeNode(node->right, key);
        else {
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = node->left == nullptr ? node->right : node->left;
                delete node;
                return child;
            }
            Node* next = node->right;
            while (next->left != nullptr) next = next->left;
            node->key = next->key;
            node->value = next->value;
            node->right = removeNode(node->right, next->key);
        }
        return balance(node);
    }

    void collect(Node* node, long long low, long long high, vector<int>& result) {
        if (node == nullptr) return;
        if (low < node->key) collect(node->left, low, high, result);
        if (node->key >= low && node->key <= high) result.push_back(node->value);
        if (node->key < high) collect(node->right, low, high, result);
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() { root = nullptr; }
    ~AVLTree() { destroy(root); }

    void insert(long long key, int value) { root = insertNode(root, key, value); }
    void remove(long long key) { root = removeNode(root, key); }
    int height() { return heightOf(root); }

    bool exists(long long key) {
        Node* current = root;
        while (current != nullptr) {
            if (key < current->key) current = current->left;
            else if (key > current->key) current = current->right;
            else return true;
        }
        return false;
    }

    vector<int> valuesBetween(long long low, long long high) {
        vector<int> result;
        collect(root, low, high, result);
        return result;
    }
};

class Graph {
    vector<string> names;
    vector<vector<int>> neighbours;

    int findNode(string name) {
        name = toLower(name);
        for (int i = 0; i < (int)names.size(); i++)
            if (toLower(names[i]) == name) return i;
        return -1;
    }

public:
    int addNode(string name) {
        int node = findNode(name);
        if (node != -1) return node;
        names.push_back(name);
        neighbours.push_back(vector<int>());
        return (int)names.size() - 1;
    }

    void addEdge(string a, string b) {
        int x = addNode(a), y = addNode(b);
        if (x == y) return;
        for (int n : neighbours[x])
            if (n == y) return;
        neighbours[x].push_back(y);
        neighbours[y].push_back(x);
    }

    vector<string> relatedTopics(string topic, int maxCount) {
        vector<string> result;
        int start = findNode(topic);
        if (start == -1) return result;

        vector<int> distance(names.size(), -1);
        queue<int> waiting;
        distance[start] = 0;
        waiting.push(start);

        while (!waiting.empty() && (int)result.size() < maxCount) {
            int current = waiting.front();
            waiting.pop();
            if (distance[current] == 2) continue;
            for (int next : neighbours[current]) {
                if (distance[next] != -1 || (int)result.size() >= maxCount) continue;
                distance[next] = distance[current] + 1;
                result.push_back(names[next]);
                waiting.push(next);
            }
        }
        return result;
    }
};