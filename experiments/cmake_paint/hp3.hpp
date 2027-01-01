#pragma once
#include "hp2.hpp"
namespace paint {
struct Brush {
    Tool tool=Pen;
    int radius=4,alpha=255;
    Color ink=black;
    BrushTip tip=Round;
    bool soft()const{return tip==Soft&&tool!=Erase&&radius>0;}
    int strength(double distanceSquared)const{
        if(!soft())return alpha;
        return max(0,int(lround(alpha*(1-sqrt(distanceSquared)/(radius+0.5)))));
    }
    template<class Surface> void stamp(Surface& c,int x,int y)const{
        for(int j=-radius;j<=radius;j++){
            int n=int(sqrt(radius*radius-j*j));
            for(int i=-n;i<=n;i++)c.put(x+i,y+j,tool==Erase?0u:ink,strength(i*i+j*j),soft());
        }
    }
    // Rasterize a round-ended segment by visiting only pixels near its axis.
    template<class Surface> void line(Surface& c,Point a,Point b)const{
        int vx=b.x-a.x,vy=b.y-a.y;
        if(radius==0){
            int n=max({abs(vx),abs(vy),1});
            for(int i=0;i<=n;i++)stamp(c,a.x+vx*i/n,a.y+vy*i/n);
            return;
        }
        bool flip=abs(vy)>abs(vx);
        if(flip){swap(a.x,a.y);swap(b.x,b.y);}
        if(a.x>b.x)swap(a,b);
        int dx=b.x-a.x,dy=b.y-a.y;
        if(!dx){stamp(c,flip?a.y:a.x,flip?a.x:a.y);return;}
        double norm=double(dx)*dx+double(dy)*dy,inv=1.0/norm;
        int extent=int(ceil(radius*sqrt(norm)/dx))+1;
        int w=flip?c.im.h:c.im.w,h=flip?c.im.w:c.im.h;
        Color col=tool==Erase?0u:ink;
        for(int x=max(0,a.x-radius);x<=min(w-1,b.x+radius);x++){
            double center=a.y+double(clamp(x,a.x,b.x)-a.x)*dy/dx;
            int lo=max(0,int(floor(center))-extent),hi=min(h-1,int(ceil(center))+extent);
            for(int y=lo;y<=hi;y++){
                double u=x-a.x,v=y-a.y,t=clamp((u*dx+v*dy)*inv,0.0,1.0);
                double ex=u-t*dx,ey=v-t*dy;
                if(ex*ex+ey*ey<=radius*radius+1e-8)
                    c.put(flip?y:x,flip?x:y,col,strength(ex*ex+ey*ey),soft());
            }
        }
    }
    vector<Point> outline(Point a,Point b,int step=1)const;
    void shape(Canvas& c,Point a,Point b)const;
    void flood(Canvas& c,Point a)const;
};
template<class Surface> void drawStroke(Surface& canvas,const Stroke& s){
    Brush b;b.radius=s.radius;b.alpha=s.alpha;b.ink=s.ink;b.tip=s.tip;
    auto p=s.points.front();
    b.stamp(canvas,p.x,p.y);
    for(size_t i=1;i<s.points.size();i++)b.line(canvas,s.points[i-1],s.points[i]);
}
Image renderStrokes(int w,int h,const Strokes& strokes);
}
