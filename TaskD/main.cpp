#include "algos.h"

#include <sstream>

#include <iomanip>

vector<int> sizesFrom(string s){
    vector<int> out;

    stringstream ss(s);
    string t;
    
    while(getline(ss,t,',')) out.push_back(atoi(t.c_str()));
    return out;
}


void doFrac(string root,vector<int> sizes,int k,int reps){

    FILE* out=fopen("results_frac.csv","w");
    fprintf(out,"n,id,family,strategy,value,time_us,items_taken,valid,gap_pct\n");

    
    for(int n : sizes){
    
        printf("n=%d loading\n",n);
        vector<Inst> v=loadSize(root,n,k);
        
        printf("  got %d\n",(int)v.size());

        
        double gapsum[4]={0,0,0,0};
        
        int bad=0;
        
        for(auto& in : v){
            double ref=refFrac(in);
        
            for(int s=1;s<=3;s++){
                GRun g=timeGreedy(in,s,reps);
            
                string why="";
                
                bool ok=checkFrac(in,g.res,why);
                
                if(!ok){ bad++; printf("  PROBLEM %s s=%d %s\n",in.id.c_str(),s,why.c_str()); }
                double gap=0;
                
                if(ref>0) gap=(ref-g.res.val)/ref*100.0;
                gapsum[s]+=gap;
                fprintf(out,"%d,%s,%s,%d,%.4f,%.3f,%d,%d,%.4f\n",n,in.id.c_str(),in.fam.c_str(),s,g.res.val,g.us,(int)g.res.taken.size(),ok?1:0,gap);
            }




            
        }
        if(v.size()>0)
            
            printf("  gap  s1 %.2f  s2 %.2f  s3 %.2f  bad %d\n",gapsum[1]/v.size(),gapsum[2]/v.size(),gapsum[3]/v.size(),bad);
    }
    fclose(out);
    
    printf("done\n");
}

void doRun01(string root,vector<int> sizes,int k,int reps,double tmax,long memMB){
    
    FILE* out=fopen("results_01.csv","w");
    
    fprintf(out,"algo,n,id,family,capacity,status,value,time_ms,extra_kb,valid,same_as_ref\n");
    vector<pair<string,Algo>> algos=allAlgos();

    
    for(int n : sizes)
    {
        printf("n=%d loading\n",n);
    
        vector<Inst> v=loadSize(root,n,k);

        for(int a=0;a<(int)algos.size();a++){
        
            int okc=0,tout=0,mem=0,other=0,wrong=0;
            
            for(auto& in : v){
                Run r=bench(algos[a].second,in,reps,tmax,memMB);
            
                string why="";
                
                int valid=-1,same=-1;
                if(r.status=="ok"){
                
                    valid=check01(in,r.val,r.items,why)?1:0;
                    long long ref=refDP(in);
                    
                    if(ref>=0) same=(ref==r.val)?1:0;
                    
                    if(valid==0 || same==0) wrong++;
                    okc++;
                }
                else if(r.status=="timeout") tout++;
            
                else if(r.status=="memory") mem++;
            else other++;

                fprintf(out,"%s,%d,%s,%s,%lld,%s,%lld,%.3f,%ld,%d,%d\n",algos[a].first.c_str(),n,in.id.c_str(),in.fam.c_str(),in.cap,r.status.c_str(),r.val,r.ms,r.kb,valid,same);
            }
            
            
            printf("  %s ok %d timeout %d memory %d crash %d wrong %d\n",algos[a].first.c_str(),okc,tout,mem,other,wrong);
        }
        
    }
    fclose(out);
    
    printf("done\n");
}

void doCheck(string root,vector<int> sizes,int k){
    
    for(int n : sizes){
        vector<Inst> v=loadSize(root,n,k);
        int viol=0,noref=0,tested=0;
    
        for(auto& in : v){
            long long d=refDP(in);
        
            if(d<0){ noref++; continue; }
            
            tested++;
            double f=refFrac(in);
            
            if(f+1e-6<d){ viol++; printf("  BAD %s\n",in.id.c_str()); }
        }
        
        printf("n=%d loaded %d tested %d problems %d noref %d\n",n,(int)v.size(),tested,viol,noref);
    
    
    
    }





}

void doShow(string root,int n,string id){
    vector<Inst> v=loadSize(root,n,1000);
    for(auto& in : v){
        if(in.id!=id) continue;
        printf("%s  n=%d  W=%lld\n",in.id.c_str(),in.n,in.cap);
        for(int s=1;s<=3;s++)
        {
            FracRes r=greedyFrac(in.w,in.p,in.cap,s);
            printf("\nS%d value %.4f\n",s,r.val);
            for(auto& t : r.taken)
                printf("  item %d  w %lld  p %lld  took %.4f\n",t.first+1,in.w[t.first],in.p[t.first], t.second);
        }
        return;
    }
    printf("not found\n");
}

int main(int argc,char** argv)
{
    if(argc<5){
        printf("usage:\n");
        printf("  ./bench check <root> <sizes> <k>\n");
        printf("  ./bench frac <root> <sizes> <k> <reps>\n");
        printf("  ./bench run01 <root> <sizes> <k> <reps> <timeout_s> <memMB>\n");
        printf("  ./bench show <root> <n> <id>\n");
        return 1;
    }
    string mode=argv[1];
    string root=argv[2];
    if(mode=="show"){ doShow(root,atoi(argv[3]),argv[4]); return 0; }
    vector<int> sizes=sizesFrom(argv[3]);
    int k=atoi(argv[4]);

    if(mode=="check") doCheck(root,sizes,k);
    else if(mode=="frac" && argc>=6) doFrac(root,sizes,k,atoi(argv[5]));
    else if(mode=="run01" && argc>=8) doRun01(root,sizes,k,atoi(argv[5]),atof(argv[6]),atol(argv[7]));
    else { printf("wrong arguments\n"); return 1; }
    return 0;
}
