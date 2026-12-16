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
    int index;        // item_index from the csv (starts at 1)
    long long weight;
    long long profit;
};

struct Instance {
    string id;        // ex: KB000001
    string family;    // ex: uncorrelated
    int n;
    int replicate;
    long long capacity;
    vector<Item> items;
};

// result returned by every algorithm
struct Result {
    long long value = 0;          // best total profit found
    long long weight = 0;         // total weight of the chosen items
    vector<int> chosen;           // item indexes (1-based, like in the csv)
    bool timeout = false;         // true if we stopped before the end
    long long nodes = 0;          // number of nodes of the decision tree visited
    long long memBytes = 0;       // memory used by the exploration (stack)
    int maxDepth = 0;             // deepest level reached / biggest stack size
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
