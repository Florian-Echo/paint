#pragma once
#include "hp6.hpp"
#include <sstream>
#include <iomanip>
namespace paint {
// PT2 stores each plane as a complete lossless image code.
// All integer fields are decimal, followed by one checksum for the entire body.
constexpr size_t projectMax=68u*1024*1024;
inline string projectCode(const Canvas& c,const Brush& b){
    string out="PT2:"+to_string(c.layers.size())+" "+to_string(c.active)+" "+
        to_string(b.ink)+" "+to_string(b.radius)+" "+to_string(b.alpha)+"\n";
    for(int i=0;i<int(c.layers.size());i++){
        auto& l=c.layers[i];
        out+=to_string(l.visible)+" "+to_string(l.locked)+" "+to_string(l.opacity)+" "+l.name+"\n";
        Image plane(1,1);plane.w=c.im.w;plane.h=c.im.h;
        plane.p=c.pixels(i);
        string code=encode(plane);
        if(code.empty()||out.size()+code.size()+16>projectMax)return {};
        out+=code;out+='\n';
    }
    char buf[12];snprintf(buf,sizeof buf,"%08X",crc(out,0,out.size()));
    out+=buf;return out;
}
inline bool loadProject(const string& s,Canvas& dest,Brush& b){
    if(s.compare(0,4,"PT2:")){
        Image im(1,1);
        if(!decode(s,im,b))return false;
        dest=Canvas(move(im));return true;
    }
    if(s.size()<20||s.size()>projectMax)return false;
    size_t n=s.find_last_not_of("\r\n \t");
    if(n==string::npos||n<12)return false;
    n-=7;
    char buf[12];snprintf(buf,sizeof buf,"%08X",crc(s,0,n));
    if(s.compare(n,8,buf))return false;
    size_t pos=4;
    auto line=[&](size_t maxLen){
        auto end=s.find('\n',pos);
        if(end>=n||end-pos>maxLen)return string();
        auto part=s.substr(pos,end-pos);pos=end+1;return part;
    };
    int count,selected;Brush next=b;
    istringstream header(line(100));
    if(!(header>>count>>selected>>next.ink>>next.radius>>next.alpha)||
        count<1||count>8||selected<0||selected>=count||next.radius<0||next.radius>32||
        next.alpha<1||next.alpha>255||(next.ink>>24)!=255)return false;
    Canvas c(Image(1,1));
    for(int i=0;i<count;i++){
        Layer l;istringstream meta(line(120));
        if(!(meta>>l.visible>>l.locked>>l.opacity)||l.opacity<0||l.opacity>255)return false;
        getline(meta>>ws,l.name);
        if(l.name.empty()||l.name.size()>48||l.name.find_first_of("\r\n")!=string::npos)return false;
        auto code=line(21*1024*1024);Image im(1,1);
        if(code.compare(0,4,"IM1:")||!decode(code,im,next))return false;
        if(!i){
            c=Canvas(move(im));if(count>c.limit())return false;
            c.layers[0]=move(l);
        }else{
            if(im.w!=c.im.w||im.h!=c.im.h)return false;
            l.pixels=move(im.p);c.layers.push_back(move(l));
        }
    }
    if(pos!=n)return false;
    c.select(selected);dest=move(c);b=next;return true;
}
inline string readProject(const string& path){
    ifstream f(path,ios::binary|ios::ate);auto n=f.tellg();
    if(n<=0||n>streamoff(projectMax))return {};
    string s(size_t(n),0);f.seekg(0);
    if(!f.read(s.data(),n))return {};
    return s;
}
}
