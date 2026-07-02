#pragma once
#include <string>
#include <unordered_map>
using namespace std;

struct LRUNode {
    string key;
    LRUNode* prev;
    LRUNode* next;
    LRUNode(const string& k) : key(k), prev(nullptr), next(nullptr) {}
};

class LRUCache {
private:
    int capacity;
    unordered_map<string, LRUNode*> map;
    LRUNode* head;
    LRUNode* tail;

    void removeNode(LRUNode* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void insertAtFront(LRUNode* node) {
        node->next = head->next;
        node->prev = head;
        head->next->prev = node;
        head->next = node;
    }

public:
    LRUCache(int cap) : capacity(cap) {
        head = new LRUNode("__head__");
        tail = new LRUNode("__tail__");
        head->next = tail;
        tail->prev = head;
    }

    ~LRUCache() {
        LRUNode* curr = head;
        while (curr) {
            LRUNode* next = curr->next;
            delete curr;
            curr = next;
        }
    }

    void touch(const string& key) {
        if (map.find(key) != map.end()) {
            removeNode(map[key]);
            insertAtFront(map[key]);
        } else {
            LRUNode* node = new LRUNode(key);
            map[key] = node;
            insertAtFront(node);
        }
    }

    void remove(const string& key) {
        if (map.find(key) == map.end()) return;
        removeNode(map[key]);
        delete map[key];
        map.erase(key);
    }

    string getEvictKey() {
        if ((int)map.size() <= capacity) return "";
        return tail->prev->key;
    }
};