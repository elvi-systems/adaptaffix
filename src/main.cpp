// AdaptAffix. Input is UTF-8 and already normalized, one sentence per line.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
using namespace std;
using U=uint64_t;
constexpr unsigned slots=1u<<23;
struct Weight {float value=0, squared=0;};
using Features=vector<U>;

U hashword(string_view word) {
    U h=14695981039346656037ULL;
    for(unsigned char c:word) h=(h^c)*1099511628211ULL;
    return h;
}

Features context(const vector<string>& sentence,int i,int pair) {
    U seed=1299827ULL*(1+pair);
    Features f{seed};
    vector<string> neighbors;
    for(int offset:{-1,1,-2,2,-3,3}){
        int j=i+offset;
        string t=j<0?"<s>":j>=int(sentence.size())?"</s>":sentence[j];
        neighbors.push_back(t);
        f.push_back(seed+hashword(t)+offset*100003ULL);
    }
    f.push_back(seed+hashword(neighbors[0]+" "+neighbors[1]));
    for(int j=0;j<4;j++){
        const auto& t=neighbors[j];
        if(t[0]=='<')continue;
        vector<size_t> pos;
        for(size_t k=0;k<t.size();k++)
            if((t[k]&192)!=128)pos.push_back(k);
        for(size_t n:{2,3,4})if(pos.size()>n){
            f.push_back(seed+hashword(t.substr(pos[pos.size()-n]))+815839ULL*(j+1));
            f.push_back(seed+hashword(t.substr(0,pos[n]))+2020553ULL*(j+1));
        }
    }
    return f;
}

struct Model{
    vector<Weight> weights=vector<Weight>(slots);
    map<string,int> labels;
    U signature=0;
    explicit Model(const string& file){
        ifstream in(file);
        string line;
        while(getline(in,line)){
            istringstream row(line);string a,b,extra;
            if(!(row>>a))continue;
            if(!(row>>b)||row>>extra||a==b||labels.count(a)||labels.count(b))
                throw runtime_error("expected two distinct, unused tokens per line");
            signature=signature*1000003+hashword(a+" "+b);
            labels[a]=int(labels.size());labels[b]=int(labels.size());
        }
        if(labels.empty())throw runtime_error("missing or empty pair file");
    }
    // Text checkpoint includes AdaGrad state, so training can resume.
    void load(const string& path){
        ifstream in(path);string tag;U sig;unsigned n;
        if(!(in>>tag>>sig>>n)||tag!="AFF1"||sig!=signature||n>slots)
            throw runtime_error("invalid checkpoint or different pair list");
        for(unsigned j=0;j<n;j++){
            unsigned i; Weight w;
            if(!(in>>i>>w.value>>w.squared)||i>=slots||!isfinite(w.value)||
                !isfinite(w.squared)||w.squared<0)throw runtime_error("invalid weight");
            weights[i]=w;
        }
        in>>ws;if(!in.eof())throw runtime_error("trailing checkpoint data");
    }
    void save(const string& path) const{
        ofstream out(path);
        auto active=[](Weight w){return w.squared>0||w.value!=0;};
        out<<"AFF1 "<<signature<<' '<<count_if(weights.begin(),weights.end(),active)<<'\n'<<setprecision(9);
        for(unsigned i=0;i<slots;i++)if(active(weights[i]))
            out<<i<<' '<<weights[i].value<<' '<<weights[i].squared<<'\n';
        out.close();if(!out)throw runtime_error("checkpoint write failed");
    }
    double process(const vector<string>& words,double rate){
        double sum=0;
        for(int i=0;i<int(words.size());i++){
            auto it=labels.find(words[i]);if(it==labels.end())continue;
            int y=it->second%2;
            auto features=context(words,i,it->second/2);
            double z=0;
            for(U f:features)z+=weights[f&(slots-1)].value;
            double p=1./(1+exp(-clamp(z,-30.,30.)));
            if(rate>0)for(U f:features){
                auto& w=weights[f&(slots-1)];
                double error=y-p;
                w.squared+=error*error;
                w.value+=rate*error/sqrt(w.squared+.1);
            }
            sum+=log10(y?p:1-p);
        }
        return sum;
    }
};

int main(int argc,char** argv)try{
    if(argc<4)throw runtime_error("use train PAIRS OUT, tune PAIRS IN OUT [RATE], or score PAIRS IN");
    string mode=argv[1];
    bool tune=mode=="tune",score=mode=="score";
    if(tune?(argc!=5&&argc!=6):((!score&&mode!="train")||argc!=4))
        throw runtime_error("invalid command or arguments");
    Model model(argv[2]);
    if(tune||score)model.load(argv[3]);
    double rate=.12;
    if(argc==6){
        size_t end;rate=stod(argv[5],&end);
        if(argv[5][end]||!(rate>0&&rate<=1))throw runtime_error("rate must be in (0,1]");
    }
    string line;
    cout<<setprecision(12);
    while(getline(cin,line)){
        istringstream row(line);vector<string> words;string w;
        while(row>>w)words.push_back(w);
        auto result=model.process(words,score?0:rate);
        if(score)cout<<result<<'\n';
    }
    if(cin.bad())throw runtime_error("input read failed");
    if(!score)model.save(argv[tune?4:3]);
    return 0;
}catch(const exception& e){cerr<<e.what()<<'\n';return 1;}
