#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <deque>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
namespace paint {
using namespace std;
using Color = uint32_t; // straight-alpha ARGB
constexpr Color white=0xffffffffu, black=0xff172338u;
inline bool valid(int w,int h){
    return w>0 && h>0 && w<=2560 && h<=2560 && w*h<=2560*1440;
}
struct Image {
    int w,h;
    vector<Color> p;
    Image(int w=1920,int h=1080):w(w),h(h),p(w*h,white){}
    bool inside(int x,int y)const{return x>=0&&x<w&&y>=0&&y<h;}
    Color& at(int x,int y){return p[y*w+x];}
};
struct Point {int x,y;};
enum Tool {Pen,Erase,Fill,Pick,Line,Box,Oval,Pan};
}
