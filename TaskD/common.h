#pragma once
#include <iostream>
#include <fstream>

#include <vector>

#include <string>
#include <unordered_map>
#include <algorithm>
#include <cstdio>

#include <cstdlib>
using namespace std;

struct Inst {
    string id;
    string fam;

int n;
    long long cap;

vector<long long> w;
    vector<long long> p;
    bool want = false;
};

vector<string> cut(string line){
    if(!line.empty() && line.back()=='\r') line.pop_back();

    vector<string> out;
    string cur="";
    
    for(int i=0;i<(int)line.size();i++){
        if(line[i]==',') { out.push_back(cur); cur=""; }
    
        else cur+=line[i];
    }
    out.push_back(cur);
    return out;
}


vector<Inst> readInst(string path){
    vector<Inst> v;
    ifstream f(path);

    if(!f){ printf("cant open %s\n", path.c_str()); return v; }
    string line;
    
    getline(f,line);
    while(getline(f,line))
    {
        if(line.size()<3) continue;
        vector<string> c=cut(line);
        Inst x;
        x.id=c[0];
        x.fam=c[1];
    
        x.n=atoi(c[2].c_str());
        x.cap=atoll(c[4].c_str());
        v.push_back(x);
    }
    return v;
}

int pick(vector<Inst>& v,int k){
    unordered_map<string,int> seen;
    int tot=0;
    
    for(int i=0;i<(int)v.size();i++){
    
        if(seen[v[i].fam]<k){
            v[i].want=true;
        
            seen[v[i].fam]++;
            tot++;
        }
    }
    return tot;
}

void readItems(string path,vector<Inst>& v){
    unordered_map<string,int> where;
    int left=0;
    for(int i=0;i<(int)v.size();i++){
        
        if(!v[i].want) continue;
        where[v[i].id]=i;
        v[i].w.reserve(v[i].n);
        
        v[i].p.reserve(v[i].n);
        left++;
    }
    ifstream f(path);
    if(!f){ printf("cant open %s\n", path.c_str()); return; }
    
    string line;
    getline(f,line);
    while(left>0 && getline(f,line))
    {
        size_t pos=line.find(',');
    
        if(pos==string::npos) continue;
        auto it=where.find(line.substr(0,pos));
        
        if(it==where.end()) continue;
        vector<string> c=cut(line);
        Inst& x=v[it->second];
        x.w.push_back(atoll(c[2].c_str()));
        
        x.p.push_back(atoll(c[3].c_str()));
        if((int)x.w.size()==x.n) left--;
   
    
    
    
    }
}

vector<Inst> loadSize(string root,int n,int k){
    char nn[16];
    sprintf(nn,"%04d",n);
    
    
    string dir=root+"/knapsack_n"+nn+"/";
    vector<Inst> all=readInst(dir+"instances_n"+nn+".csv");
    pick(all,k);
    
    readItems(dir+"items_n"+nn+".csv",all);
    vector<Inst> out;
    int bad=0;
    
    for(int i=0;i<(int)all.size();i++){
    
        
        
        
        if(!all[i].want) continue;
        if((int)all[i].w.size()!=all[i].n){ bad++; continue; }
        out.push_back(all[i]);
    }
    
    
    if(bad) printf("missing items %d\n",bad);
    return out;








}
