#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <mutex>
#include <csignal>
#include <cstring>
#include <chrono>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include "../include/hashmap.h"
#include "../include/ttll.h"
#include "../include/lru.h"
#include "../include/persistence.h"
using namespace std;

HashMap store;
TTLManager ttlManager;
LRUCache lruCache(5);
mutex storeMutex;

void onShutdown(int sig) {
    cout << "\nShutting down...\n";
    lock_guard<mutex> lock(storeMutex);
    saveToDisk(store);
    exit(0);
}

string handleCommand(const string& line) {
    istringstream ss(line);
    string cmd;
    ss >> cmd;

    lock_guard<mutex> lock(storeMutex);

    if (cmd == "SET") {
        string key, val;
        ss >> key >> val;
        lruCache.touch(key);
        string evict = lruCache.getEvictKey();
        if (!evict.empty()) {
            store.del(evict);
            ttlManager.removeExpire(evict);
            lruCache.remove(evict);
            cout << "Evicted (LRU): " << evict << "\n";
        }
        store.set(key, val);
        ttlManager.removeExpire(key);
        return "+OK\n";

    } else if (cmd == "GET") {
        string key;
        ss >> key;
        if (ttlManager.getTTL(key) == -2) {
            store.del(key);
            lruCache.remove(key);
            return "$-1\n";
        }
        string val = store.get(key);
        if (!val.empty()) lruCache.touch(key);
        return val.empty() ? "$-1\n" : val + "\n";

    } else if (cmd == "DEL") {
        string key;
        ss >> key;
        ttlManager.removeExpire(key);
        lruCache.remove(key);
        return store.del(key) ? ":1\n" : ":0\n";

    } else if (cmd == "EXISTS") {
        string key;
        ss >> key;
        if (ttlManager.getTTL(key) == -2) return ":0\n";
        return store.exists(key) ? ":1\n" : ":0\n";

    } else if (cmd == "EXPIRE") {
        string key;
        long long seconds;
        ss >> key >> seconds;
        if (!store.exists(key)) return ":0\n";
        ttlManager.setExpire(key, seconds);
        return ":1\n";

    } else if (cmd == "TTL") {
        string key;
        ss >> key;
        long long t = ttlManager.getTTL(key);
        return ":" + to_string(t) + "\n";

    } else if (cmd == "SAVE") {
        saveToDisk(store);
        return "+OK\n";
    }

    return "-ERR unknown command\n";
}

void expiryWorker() {
    while (true) {
        this_thread::sleep_for(chrono::seconds(1));
        lock_guard<mutex> lock(storeMutex);
        vector<string> expired = ttlManager.collectExpired();
        for (const string& key : expired) {
            store.del(key);
            lruCache.remove(key);
            cout << "Expired: " << key << "\n";
        }
    }
}

void handleClient(int clientFd) {
    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = read(clientFd, buffer, sizeof(buffer) - 1);
        if (bytes <= 0) break;
        string line(buffer);
        line.erase(line.find_last_not_of("\r\n") + 1);
        string response = handleCommand(line);
        write(clientFd, response.c_str(), response.size());
    }
    close(clientFd);
    cout << "Client disconnected\n";
}

int main() {
    signal(SIGINT, onShutdown);

    {
        lock_guard<mutex> lock(storeMutex);
        loadFromDisk(store);
    }

    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(6379);

    if (::bind(serverFd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        cerr << "Bind failed\n";
        return 1;
    }

    listen(serverFd, 10);
    cout << "kvstore listening on port 6379...\n";

    thread(expiryWorker).detach();

    while (true) {
        sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        int clientFd = accept(serverFd, (sockaddr*)&clientAddr, &clientLen);
        if (clientFd < 0) continue;
        cout << "New client connected\n";
        thread(handleClient, clientFd).detach();
    }

    close(serverFd);
    return 0;
}