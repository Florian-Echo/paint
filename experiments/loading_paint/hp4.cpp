#include "hp4.hpp"

namespace paint {

size_t History::memory(const Change& change){
        size_t amount=change.size()*sizeof(Tile);
        if(change.strokes){
            // Count shared snapshots conservatively to bound repeated transforms.
            for(auto& s:*change.strokes)amount+=sizeof(Stroke)+sizeof(void*)*4+s->points.capacity()*sizeof(Point);
        }
        return amount;
    }

void History::trim(){
        while(bytes>24*1024*1024||back.size()+forward.size()>100){
            if(back.size()+forward.size()<=1)break;
            auto& stack=back.size()>1||forward.empty()?back:forward;
            bytes-=memory(stack.front());stack.pop_front();
        }
    }

void History::commit(Canvas& c,Scene previous){
        if(c.pending.empty()&&!previous)return;
        for(auto& a:forward)bytes-=memory(a);
        forward.clear();
        back.emplace_back();back.back().swap(c.pending);back.back().layer=c.active;
        back.back().strokes=move(previous);
        c.index.fill(0);
        bytes+=memory(back.back());trim();
    }

void History::step(Canvas& c,bool redo){
        auto& src=redo?forward:back;
        auto& dst=redo?back:forward;
        if(src.empty())return;
        bytes-=memory(src.back());
        c.select(src.back().layer);c.exchange(src.back());
        dst.emplace_back();dst.back().swap(src.back());dst.back().layer=c.active;
        if(src.back().strokes){
            dst.back().strokes=move(c.current().strokes);
            c.current().strokes=move(src.back().strokes);
        }
        bytes+=memory(dst.back());src.pop_back();trim();
    }

}
