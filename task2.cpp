#include <bits/stdc++.h>
using namespace std;
struct Task{
    string id;
    int burst,remaining;
    vector<string>mem;
    int memptr=0;
};
class Cache{
public:
    int capacity;
    deque<string>q; //double ended queue to maintan fifo order
    unordered_set<string>s;
    Cache(int cap){
        capacity=cap;
    }
    bool contains(const string&x){
        return s.count(x);
    }
    string insert(const string&x){ //for inserting block into cache
        if(contains(x))return "";
        string evicted="";
        if(q.size()==capacity){ //if cache is full evict the oldest element
            evicted=q.front();
            q.pop_front();
            s.erase(evicted);
        }
        q.push_back(x);
        s.insert(x);
        return evicted;
    }
    string state()const{ //function for returning the current state of cache as a readable string
        string res="[";
        for(int i=0;i<q.size();i++){
            res+=q[i];
            if(i!=q.size()-1)res+=", ";
        }
        res+="]";
        return res;
    }
};
struct Result{ 
    string level;
    int latency;
    string ev1,ev2,ev3;
};
Result accessmem(const string&block,Cache&l1,Cache&l2,Cache&l3,int&ramaccesses){ //simulates memory hierarchy 
    Result r;
    if(l1.contains(block)){ //L1 cache hit
        r.level="L1";
        r.latency=4;
        return r;
    }
    if(l2.contains(block)){ //L2 cache hit(l1 missed)
        r.level="L2";
        r.latency=12;
        r.ev1=l1.insert(block);
        return r;
    }
    if(l3.contains(block)){ //L3 cache hit(missed L1 & L2)
        r.level="L3";
        r.latency=40;
        r.ev2=l2.insert(block);
        r.ev1=l1.insert(block);
        return r;
    }
    r.level="RAM"; //missed all caches so now it fetches from ram
    r.latency=200;
    ramaccesses++;
    r.ev3=l3.insert(block); //store fetched block into L3, L2 AND L1
    r.ev2=l2.insert(block);
    r.ev1=l1.insert(block);
    return r;
}
int main(){
    ifstream fin("input_task2.txt");
    vector<Task>tasks;
    string line;
    while(getline(fin,line)){
        if(line.empty())continue;
        stringstream ss(line);
        Task t;
        string temp;
        ss>>temp;
        ss>>t.id;
        ss>>temp;
        ss>>t.burst;
        t.remaining=t.burst;
        ss>>temp;
        while(ss>>temp){
            t.mem.push_back(temp);
        }
        tasks.push_back(t);
    }
    queue<int>ready;  //stores indexes of tadks waiting for cpu time
    for(int i=0;i<tasks.size();i++){
        ready.push(i);
    }
    Cache l1(32),l2(128),l3(512);
    int quantum=3, cycle=1,ramaccesses=0, completed=0; //quantum=3 isrobin round time quantum size
    while(!ready.empty()){ //main scheduling loop
        int idx=ready.front();
        ready.pop();
        int run=min(quantum,tasks[idx].remaining); //it runs for how many cycles?(min of quantum or remaining time)
        for(int i=0;i<run;i++){
            string block=tasks[idx].mem[tasks[idx].memptr]; 
            tasks[idx].memptr=(tasks[idx].memptr+1)%tasks[idx].mem.size(); //move me ptr forward cyclically
            string l1Before=l1.state();
            string l2Before=l2.state();
            string l3Before=l3.state();
            Result res=accessmem(block,l1,l2,l3,ramaccesses); //perform memory hierarchy simulation for this block
            cout<<"Cycle "<<cycle<<" - Running: "<<tasks[idx].id<<" Requesting: "<<block<<"\n";
            if(res.level=="L1"){ //print cache hit/miss response
                cout<<"L1: "<<l1Before<<" -> HIT ("<<res.latency<<" cycles)\n";
            }
            else if(res.level=="L2"){
                cout<<"L1:"<<l1Before<<"-> MISS\n";
                cout<<"L2:"<<l2Before<<" ->HIT ("<<res.latency<<" cycles)\n";
                cout<<"Promoting "<<block<<" -> L1\n";
            }
            else if(res.level=="L3"){
                cout<<"L1: "<<l1Before<<" -> MISS\n";
                cout<<"L2:"<<l2Before<<" ->MISS\n";
                cout<<"L3: "<<l3Before<<" -> HIT ("<<res.latency<<" cycles)\n";
                cout<<"Promoting "<<block<<" -> L2 -> L1\n";
            }
            else{
                cout<<"L1: "<<l1Before<<" -> MISS\n";
                cout<<"L2: "<<l2Before<<" -> MISS\n";
                cout<<"L3: "<<l3Before<<" -> MISS\n";
                cout<<"Fetching from RAM ("<<res.latency<<" cycles)\n";
            }
            cout<<"L1: "<<l1.state(); //print updated state of caches+ if any blocks are evicted
            if(res.ev1!="")cout<<" ("<<res.ev1<<" evicted)";
            cout<<"\n";
            cout<<"L2: "<<l2.state();
            if(res.ev2!="")cout<<" ("<<res.ev2<<" evicted)";
            cout<<"\n";
            cout<<"L3: "<<l3.state();
            if(res.ev3!="")cout<<" ("<<res.ev3<<" evicted)";
            cout<<"\n\n";
            tasks[idx].remaining--; //decrement tasks remainng time
            cycle++; //increment system time cycle counter
        }
        if(tasks[idx].remaining>0){
            ready.push(idx);
        }
        else{
            completed++;
        }
    }
    cout<<"=== Final Results ===\n";
    cout<<"Total Cycles: "<<cycle-1<<"\n";
    cout<<"Tasks Completed: "<<completed<<"\n";
    cout<<"Scheduler: Round Robin (quantum = "<<quantum<<")\n";
    cout<<"RAM Accesses: "<<ramaccesses<<"\n";
    return 0;
}