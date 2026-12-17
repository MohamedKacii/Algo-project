#pragma once
#include "common.h"

struct FracRes {
    double val=0;
    vector<pair<int,double>> taken;
};


struct It {
    int id;

long long w,p;
    double r;


};


bool byProfit(const It& a,const It& b){
    
    if(a.p!=b.p) return a.p>b.p;
    
    return a.id<b.id;
}

bool byWeight(const It& a, const It& b)
{
    
    if(a.w!=b.w) return a.w<b.w;

    
    return a.id<b.id;
}

bool byRatio(const It& a,const It& b){
    
    if(a.r!=b.r) return a.r>b.r;
    
    return a.id<b.id;
}


FracRes greedyFrac(const vector<long long>& w,const vector<long long>& p,long long cap,int s){
    int n=w.size();
    
    vector<It> a(n);
    for(int i=0;i<n;i++){
        a[i].id=i;
     
        a[i].w=w[i];
        
        a[i].p=p[i];
        a[i].r=(double)p[i]/w[i];
    }



    
    if(s==1) std::sort(a.begin(),a.end(),byProfit);
    
    else if(s==2) sort(a.begin(),a.end(),byWeight);
    
    else sort(a.begin(),a.end(),byRatio);

    FracRes res;
    
    long long rem=cap;
    
    for(int k=0;k<n;k++)
    
    {
    
        if(rem==0) break;
        
        
        if(a[k].w<=rem){
            res.taken.push_back({a[k].id,1.0});
        
            res.val+=a[k].p;
            rem-=a[k].w;
        }
            
        else
        {
            double fr=(double)rem/a[k].w;
            res.taken.push_back({a[k].id,fr});
            
            res.val+=a[k].p*fr;
            rem=0;
        }
    }
    
    return res;









}
