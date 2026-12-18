// knapsack.h
// Data structures for the 0/1 knapsack and the function that reads the dataset.
// Dataset layout: <dataset>/knapsack_nXXXX/instances_nXXXX.csv  and  items_nXXXX.csv

#ifndef KNAPSACK_H
#define KNAPSACK_H

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <cstdio>

using namespace std;

struct Item {
    int index;
    long long weight;
    long long profit;
};

struct Instance {
    string id;
    string family;
    int n;
    int replicate;
    long long capacity;
    vector<Item> items;
};

struct Result {
    long long value = 0;
    long long weight = 0;
    vector<int> chosen;
    bool timeout = false;
    long long nodes = 0;
    long long memBytes = 0;
    int maxDepth = 0;
};

// folder name looks like knapsack_n0010, knapsack_n10000
inline string sizeName(int n) {
    char buf[32];
    if (n < 10000) sprintf(buf, "n%04d", n);
    else sprintf(buf, "n%d", n);
    return string(buf);
}

// splits one csv line on commas
inline vector<string> splitLine(const string& line) {
    vector<string> parts;
    string cur;
    stringstream ss(line);
    while (getline(ss, cur, ',')) parts.push_back(cur);
    return parts;
}

// reads all the instances of size n (returns them in file order)
inline vector<Instance> loadInstances(const string& datasetDir, int n) {
    string s = sizeName(n);
    string folder = datasetDir + "/knapsack_" + s + "/";
    vector<Instance> list;
    map<string, int> pos;   // instance id -> position in list

    ifstream fin(folder + "instances_" + s + ".csv");
    if (!fin) {
        printf("cannot open %s\n", (folder + "instances_" + s + ".csv").c_str());
        return list;
    }
    string line;
    getline(fin, line); // header
    while (getline(fin, line)) {
        if (line.empty()) continue;
        if (line.back() == '\r') line.pop_back();
        vector<string> p = splitLine(line);
        Instance ins;
        ins.id = p[0];
        ins.family = p[1];
        ins.n = stoi(p[2]);
        ins.replicate = stoi(p[3]);
        ins.capacity = stoll(p[4]);
        pos[ins.id] = list.size();
        list.push_back(ins);
    }

    ifstream fit(folder + "items_" + s + ".csv");
    getline(fit, line); // header
    while (getline(fit, line)) {
        if (line.empty()) continue;
        if (line.back() == '\r') line.pop_back();
        vector<string> p = splitLine(line);
        Item it;
        it.index = stoi(p[1]);
        it.weight = stoll(p[2]);
        it.profit = stoll(p[3]);
        list[pos[p[0]]].items.push_back(it);
    }
    return list;
}

// keeps only the first k instances of each family (k <= 0 means keep all)
inline vector<Instance> sampleByFamily(const vector<Instance>& all, int k) {
    if (k <= 0) return all;
    map<string, int> count;
    vector<Instance> out;
    for (const Instance& ins : all) {
        if (count[ins.family] < k) {
            out.push_back(ins);
            count[ins.family]++;
        }
    }
    return out;
}

#endif
