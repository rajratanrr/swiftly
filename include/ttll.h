#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
using namespace std;

long long now() {
    return chrono::duration_cast<chrono::seconds>(
        chrono::steady_clock::now().time_since_epoch()
    ).count();
}

struct TTLEntry {
    long long expireAt;
    string key;
    bool operator>(const TTLEntry& o) const { return expireAt > o.expireAt; }
};

class TTLManager {
private:
    vector<TTLEntry> heap;
    unordered_map<string, long long> expireMap;

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (heap[parent] > heap[i]) {
                swap(heap[parent], heap[i]);
                i = parent;
            } else break;
        }
    }

    void heapifyDown(int i) {
        int n = heap.size();
        while (true) {
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            if (left < n && heap[smallest] > heap[left]) smallest = left;
            if (right < n && heap[smallest] > heap[right]) smallest = right;
            if (smallest == i) break;
            swap(heap[i], heap[smallest]);
            i = smallest;
        }
    }

public:
    void setExpire(const string& key, long long seconds) {
        long long expireAt = now() + seconds;
        expireMap[key] = expireAt;
        heap.push_back({expireAt, key});
        heapifyUp(heap.size() - 1);
    }

    long long getTTL(const string& key) {
        if (expireMap.find(key) == expireMap.end()) return -1;
        long long remaining = expireMap[key] - now();
        return remaining > 0 ? remaining : -2;
    }

    void removeExpire(const string& key) {
        expireMap.erase(key);
    }

    vector<string> collectExpired() {
        vector<string> expired;
        while (!heap.empty()) {
            TTLEntry& top = heap[0];
            if (expireMap.find(top.key) == expireMap.end() ||
                expireMap[top.key] != top.expireAt) {
                swap(heap[0], heap.back());
                heap.pop_back();
                if (!heap.empty()) heapifyDown(0);
                continue;
            }
            if (top.expireAt <= now()) {
                expired.push_back(top.key);
                expireMap.erase(top.key);
                swap(heap[0], heap.back());
                heap.pop_back();
                if (!heap.empty()) heapifyDown(0);
            } else break;
        }
        return expired;
    }
};