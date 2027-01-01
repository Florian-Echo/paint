#pragma once
#include <vector>

namespace paint::loader {
struct Vec { double x=0,y=0; };
struct Path {
    std::vector<Vec> points;
    std::vector<double> length;
    std::vector<double> corners;
    double total=0;
    bool closed=false;
    Vec at(double fraction) const;
    double cornerDistance(double fraction) const;
    std::vector<Vec> slice(double from,double to) const;
};
struct Design {
    Path draw,loop;
    std::vector<double> clock; // normalized weighted elapsed time at uniform arc-length samples
    double junction=0,junctionTime=0;
    double arcAtTime(double fraction) const;
};
struct Frame {
    double drawProgress=0,scale=1,base=0.65;
    double head=0,tail=.185,effect=0;
};
const Design& design();
Frame frame(double milliseconds,int variant);
Vec rotate(Vec p,int index);
}
