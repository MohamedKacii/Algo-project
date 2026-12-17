// knapsack.h
//here we put the structs and we read the files of the dataset

#ifndef KNAPSACK_H
#define KNAPSACK_H

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <cstdlib>
#include <cstdio>
using namespace std;


struct Item {
    int index;
    long long weight;
    long long profit;
};

struct Instance{
    string id;
    string family;
    int n;
    int replicate;
    long long capacity;   // the W of the bag
    vector<Item> items;
};

struct Result {
    long long value = 0;
    long long weight = 0;

    vector<int> chosen;
    bool timeout = false;
    long long nodes = 0;
    long long memBytes=0;
    int maxDepth = 0;
};


//folder is like knapsack_n0010  so we need to add the zeros
inline string sizeName( int n ){
    string s = to_string(n);
    while(s.size() < 4)
        s = "0" + s;
    return "n" + s;
}

// cut one line of the csv at every comma
inline vector<string> splitLine(string line)
{
    vector<string> parts;
    string word = "";

    for (int i = 0; i < line.size(); i++) {
        if (line[i] == ',') {
            parts.push_back(word);
            word = "";
        }
        else if (line[i] != '\r') {     // windows puts \r at the end
            word += line[i];
        }
    }
    parts.push_back( word );
    return parts;
}

//Reads all instances with size n
inline vector<Instance> loadInstances(string datasetDir, int n)
{
    string s = sizeName(n);
    string folder = datasetDir + "/knapsack_" + s + "/";

    vector<Instance> list;
    map<string,int> pos;    // id -> where it is in the list

    ifstream fin(folder + "instances_" + s + ".csv");
    if (!fin) {
        printf("Cant open the file %s\n", (folder + "instances_" + s + ".csv").c_str());
        return list;
    }

    string line;
    getline(fin, line);   //first line is the header, skip it

    while (getline(fin, line)) {
        if (line == "" || line == "\r") continue;

        vector<string> p = splitLine(line);

        Instance ins;
        ins.id = p[0];
        ins.family = p[1];
        ins.n = atoi(p[2].c_str());
        ins.replicate = atoi( p[3].c_str() );
        ins.capacity = atoll(p[4].c_str());

        pos[ins.id] = list.size();
        list.push_back(ins);
    }

    //now the items file
    ifstream fit(folder + "items_" + s + ".csv");
    getline(fit, line);

    while(getline(fit, line)) {
        if (line == "" || line == "\r") continue;
        vector<string> p = splitLine(line);

        Item it;
        it.index = atoi(p[1].c_str());
        it.weight = atoll( p[2].c_str() );
        it.profit = atoll(p[3].c_str());

        list[ pos[p[0]] ].items.push_back(it);
    }

    return list;
}


// only keep the first k of every family (if k is 0 we keep everything)
inline vector<Instance> sampleByFamily(vector<Instance> all, int k) {
    if (k <= 0)
        return all;

    map<string, int> howMany;
    vector<Instance> out;

    for (int i = 0; i < all.size(); i++)
    {
        if (howMany[all[i].family] < k) {
            out.push_back(all[i]);
            howMany[ all[i].family ]++;
        }
    }
    return out;
}

#endif
