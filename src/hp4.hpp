#pragma once
#include "hp3.hpp"
namespace paint {
struct History {
    deque<Change> back,forward;
    size_t count=0;
    void commit(Canvas& c){
        if(c.pending.empty())return;
        for(auto& a:forward)count-=a.size();
        forward.clear();
        count+=c.pending.size();
        back.emplace_back();back.back().swap(c.pending);back.back().layer=c.active;
        c.index.fill(0);
        while(back.size()>1 && (count*sizeof(Tile)>24*1024*1024 || back.size()>100)){
            count-=back.front().size();back.pop_front();
        }
    }
    void step(Canvas& c,bool redo){
        auto& src=redo?forward:back;
        auto& dst=redo?back:forward;
        if(src.empty())return;
        c.select(src.back().layer);c.exchange(src.back());
        dst.emplace_back();dst.back().swap(src.back());dst.back().layer=c.active;src.pop_back();
    }
};
}
