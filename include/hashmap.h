#pragma once
#include <string>
#include <vector>
#include <fstream>
using namespace std;

struct Node {
    string key;
    string value;
    Node* next;
    Node(const string& k, const string& v) : key(k), value(v), next(nullptr) {}
};

class HashMap {
private:
    static const int BUCKET_COUNT = 1024;
    vector<Node*> buckets;

    int hash(const string& key) const {
        unsigned long h = 5381;
        for (char c : key)
            h = ((h << 5) + h) + c;
        return h % BUCKET_COUNT;
    }

public:
    HashMap() { buckets.resize(BUCKET_COUNT, nullptr); }

    ~HashMap() {
        for (int i = 0; i < BUCKET_COUNT; i++) {
            Node* curr = buckets[i];
            while (curr) {
                Node* next = curr->next;
                delete curr;
                curr = next;
            }
        }
    }

    void set(const string& key, const string& value) {
        int idx = hash(key);
        Node* curr = buckets[idx];
        while (curr) {
            if (curr->key == key) { curr->value = value; return; }
            curr = curr->next;
        }
        Node* node = new Node(key, value);
        node->next = buckets[idx];
        buckets[idx] = node;
    }

    string get(const string& key) {
        int idx = hash(key);
        Node* curr = buckets[idx];
        while (curr) {
            if (curr->key == key) return curr->value;
            curr = curr->next;
        }
        return "";
    }

    bool del(const string& key) {
        int idx = hash(key);
        Node* curr = buckets[idx];
        Node* prev = nullptr;
        while (curr) {
            if (curr->key == key) {
                if (prev) prev->next = curr->next;
                else buckets[idx] = curr->next;
                delete curr;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    bool exists(const string& key) { return get(key) != ""; }

    void dumpToFile(ofstream& file) {
        for (int i = 0; i < BUCKET_COUNT; i++) {
            Node* curr = buckets[i];
            while (curr) {
                file << curr->key << " " << curr->value << "\n";
                curr = curr->next;
            }
        }
    }
};