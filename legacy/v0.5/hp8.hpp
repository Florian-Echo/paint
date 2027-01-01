#pragma once
#include "hp6.hpp"
#include <sstream>
namespace paint {
constexpr size_t projectMax=76u*1024*1024;

inline string projectCode(const Canvas& c,const Brush& b){
    string out="PT3:"+to_string(c.im.w)+" "+to_string(c.im.h)+" "+
        to_string(c.layers.size())+" "+to_string(c.active)+" "+to_string(b.ink)+" "+
        to_string(b.radius)+" "+to_string(b.alpha)+" "+to_string(b.tip)+"\n";
    for(int i=0;i<int(c.layers.size());i++){
        auto& l=c.layers[i];
        out+=to_string(l.visible)+" "+to_string(l.locked)+" "+to_string(l.opacity)+" "+
             (l.strokes?"S ":"R ")+l.name+"\n";
        if(l.strokes){
            out+=to_string(l.strokes->size())+"\n";
            for(auto& stroke:*l.strokes){
                auto& s=*stroke;
                out+=to_string(s.ink)+" "+to_string(s.radius)+" "+to_string(s.alpha)+" "+
                     to_string(s.tip)+" "+to_string(s.points.size());
                for(auto p:s.points)out+=" "+to_string(p.x)+" "+to_string(p.y);
                out+='\n';
            }
        }else{
            Image plane(1,1);plane.w=c.im.w;plane.h=c.im.h;plane.p=c.pixels(i);
            string code=encode(plane);
            if(code.empty())return {};
            out+=code;out+='\n';
        }
        if(out.size()+8>projectMax)return {};
    }
    char checksum[12];
    snprintf(checksum,sizeof checksum,"%08X",crc(out,0,out.size()));
    return out+checksum;
}

// Both formats use the same lossless bitmap planes and checksum envelope.
inline bool loadPlanes(const string& s,Canvas& dest,Brush& brush,bool modern){
    if(s.size()<20||s.size()>projectMax)return false;
    auto end=s.find_last_not_of("\r\n \t");
    if(end==string::npos||end<12)return false;
    size_t n=end-7,pos=4;
    char checksum[12];
    snprintf(checksum,sizeof checksum,"%08X",crc(s,0,n));
    if(s.compare(n,8,checksum))return false;
    auto line=[&](size_t maxLen){
        auto e=s.find('\n',pos);
        if(e>=n||e-pos>maxLen)return string();
        auto part=s.substr(pos,e-pos);pos=e+1;return part;
    };
    int count,selected,w=0,h=0,tip=Round;
    Brush next=brush;
    istringstream header(line(120));
    if(modern&&(!(header>>w>>h)||!valid(w,h)))return false;
    if(!(header>>count>>selected>>next.ink>>next.radius>>next.alpha)||
       count<1||count>8||selected<0||selected>=count||next.radius<0||next.radius>32||
       next.alpha<1||next.alpha>255||(next.ink>>24)!=255)return false;
    if(modern&&(!(header>>tip)||tip<Round||tip>Marker))return false;
    if(!(header>>ws).eof())return false;
    next.tip=BrushTip(tip);
    if(modern&&size_t(count)*w*h*4>48*1024*1024)return false;
    Canvas c(Image(1,1));
    for(int i=0;i<count;i++){
        Layer l;
        char type='R';
        istringstream meta(line(120));
        if(!(meta>>l.visible>>l.locked>>l.opacity)||l.opacity<0||l.opacity>255)return false;
        if(modern&&(!(meta>>type)||(type!='S'&&type!='R')))return false;
        getline(meta>>ws,l.name);
        if(l.name.empty()||l.name.size()>48||l.name.find_first_of("\r\n")!=string::npos)return false;
        Image im(1,1);
        if(type=='S'){
            auto strokes=make_shared<Strokes>();
            int total,points=0;
            istringstream size(line(24));
            if(!(size>>total)||total<0||total>maxStrokes||!(size>>ws).eof())return false;
            for(int j=0;j<total;j++){
                auto stroke=make_shared<Stroke>();
                int tipValue,amount;
                istringstream data(line(14*maxStrokePoints+64));
                if(!(data>>stroke->ink>>stroke->radius>>stroke->alpha>>tipValue>>amount)||
                   tipValue<Round||tipValue>Marker||amount<1||amount>maxStrokePoints||
                   points+amount>maxLayerPoints)return false;
                stroke->tip=BrushTip(tipValue);
                stroke->points.resize(amount);
                for(auto& p:stroke->points)if(!(data>>p.x>>p.y))return false;
                if(!(data>>ws).eof())return false;
                points+=amount;strokes->push_back(move(stroke));
            }
            if(!validScene(*strokes))return false;
            im=renderStrokes(w,h,*strokes);l.strokes=move(strokes);
        }else{
            auto code=line(21*1024*1024);
            if(code.compare(0,4,"IM1:")||!decode(code,im,next))return false;
        }
        if(!modern&&!i){w=im.w;h=im.h;}
        if(im.w!=w||im.h!=h)return false;
        if(!i){
            c=Canvas(move(im));if(count>c.limit())return false;
            c.layers[0]=move(l);
        }else{
            l.pixels=move(im.p);c.layers.push_back(move(l));
        }
    }
    if(pos!=n)return false;
    c.select(selected);dest=move(c);brush=next;return true;
}
inline bool loadProject(const string& s,Canvas& dest,Brush& b){
    if(s.compare(0,4,"PT3:")==0)return loadPlanes(s,dest,b,true);
    if(s.compare(0,4,"IM1:"))return false;
    Image im(1,1);
    if(!decode(s,im,b))return false;
    dest=Canvas(move(im));return true;
}
inline string readProject(const string& path){
    ifstream f(path,ios::binary|ios::ate);auto n=f.tellg();
    if(n<=0||n>streamoff(projectMax))return {};
    string s(size_t(n),0);f.seekg(0);
    if(!f.read(s.data(),n))return {};
    return s;
}
}
