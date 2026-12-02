#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include <list>
#include <unordered_map>
#include <memory>
#include <string>
using Page = std::uint64_t;
struct Policy { virtual bool access(Page p)=0; virtual ~Policy()=default; };
class FIFO : public Policy {
    size_t n; std::list<Page> pages;
public: explicit FIFO(size_t n):n(n){} bool access(Page p) override {
    if(std::find(pages.begin(),pages.end(),p)!=pages.end()) return false;
    if(pages.size()==n) pages.pop_front();
    pages.push_back(p); return true;
}};
class LRU : public Policy {
    size_t n; std::list<Page> pages;
public: explicit LRU(size_t n):n(n){} bool access(Page p) override {
    auto it=std::find(pages.begin(),pages.end(),p);
    if(it!=pages.end()){pages.splice(pages.end(),pages,it); return false;}
    if(pages.size()==n) pages.pop_front();
    pages.push_back(p); return true;
}};
class Clock : public Policy {
    struct Frame {Page page; bool ref;}; size_t n, hand=0; std::vector<Frame> frames;
public: explicit Clock(size_t n):n(n){} bool access(Page p) override {
    for(auto &f:frames) if(f.page==p){f.ref=true; return false;}
    if(frames.size()<n){frames.push_back({p,true}); return true;}
    while(frames[hand].ref){frames[hand].ref=false; hand=(hand+1)%n;}
    frames[hand]={p,true}; hand=(hand+1)%n; return true;
}};
class LFU : public Policy {
    struct Frame {Page page; uint64_t count;}; size_t n; std::list<Frame> frames;
public: explicit LFU(size_t n):n(n){} bool access(Page p) override {
    for(auto &f:frames) if(f.page==p){++f.count; return false;}
    if(frames.size()==n){auto victim=std::min_element(frames.begin(),frames.end(),[](auto &a,auto &b){return a.count<b.count;}); frames.erase(victim);}
    frames.push_back({p,1}); return true;
}};
inline std::unique_ptr<Policy> make_policy(const std::string &p,size_t n){
    if(p=="fifo") return std::make_unique<FIFO>(n);
    if(p=="lru") return std::make_unique<LRU>(n);
    if(p=="clock") return std::make_unique<Clock>(n);
    if(p=="lfu") return std::make_unique<LFU>(n);
    return nullptr;
}
