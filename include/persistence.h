#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include "hashmap.h"
using namespace std;

void saveToDisk(HashMap& store, const string& filename = "dump.kv") {
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Failed to open file for saving\n";
        return;
    }
    store.dumpToFile(file);
    file.close();
    cout << "Saved to " << filename << "\n";
}

void loadFromDisk(HashMap& store, const string& filename = "dump.kv") {
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "No dump file found, starting fresh\n";
        return;
    }
    string key, value;
    while (file >> key >> value) {
        store.set(key, value);
    }
    file.close();
    cout << "Loaded from " << filename << "\n";
}