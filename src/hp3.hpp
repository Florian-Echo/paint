#pragma once
#include "hp2.hpp"
namespace paint {
struct Brush {
    Tool tool=Pen;
    int radius=4,alpha=255;
    Color ink=black;
    void stamp(Canvas& c,int x,int y)const{
        for(int j=-radius;j<=radius;j++){
            int n=int(sqrt(radius*radius-j*j));
            for(int i=-n;i<=n;i++)c.put(x+i,y+j,tool==Erase?white:ink,alpha);
        }
    }
    void line(Canvas& c,Point a,Point b)const{
        int dx=b.x-a.x,dy=b.y-a.y,n=max({abs(dx),abs(dy),1});
        for(int i=0;i<=n;i++)
            stamp(c,a.x+dx*i/n,a.y+dy*i/n);
    }
    void shape(Canvas& c,Point a,Point b)const{
        if(tool==Box){
            Point u{a.x,b.y},v{b.x,a.y};
            line(c,a,u);line(c,u,b);line(c,b,v);line(c,v,a);
        }else if(tool==Oval){
            double x=(a.x+b.x)*.5,y=(a.y+b.y)*.5,rx=b.x-x,ry=b.y-y;
            int n=int(7*max(abs(rx),abs(ry)))+8;
            for(int i=0;i<n;i++){
                double t=i*6.28318530718/n;
                stamp(c,lround(x+rx*cos(t)),lround(y+ry*sin(t)));
            }
        }else line(c,a,b);
    }
    void flood(Canvas& c,Point a)const{
        auto& im=c.im;
        Color from=im.at(a.x,a.y);
        c.put(a.x,a.y,ink,alpha);
        if(im.at(a.x,a.y)==from)return;
        deque<int> q{a.y*im.w+a.x};
        while(!q.empty()){
            int k=q.front();q.pop_front();
            int x=k%im.w,y=k/im.w;
            for(Point p: {Point{x-1,y},{x+1,y},{x,y-1},{x,y+1}})
                if(im.inside(p.x,p.y)&&im.at(p.x,p.y)==from){
                    c.put(p.x,p.y,ink,alpha);
                    q.push_back(p.y*im.w+p.x);
                }
        }
    }
};
}
