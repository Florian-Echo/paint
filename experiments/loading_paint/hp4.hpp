#pragma once
#include "hp3.hpp"
namespace paint {
struct History {
    deque<Change> back,forward;
    size_t bytes=0;
    static size_t memory(const Change& change);
    void trim();
    void commit(Canvas& c,Scene previous={});
    void step(Canvas& c,bool redo);
};
}
