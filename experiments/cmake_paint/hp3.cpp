#include "hp3.hpp"

namespace paint {

vector<Point> Brush::outline(Point a,Point b,int step)const{
        if(tool==Box)return {a,{a.x,b.y},b,{b.x,a.y},a};
        if(tool!=Oval||a.x==b.x||a.y==b.y)return {a,b};
        double x=(a.x+b.x)*.5,y=(a.y+b.y)*.5,rx=(b.x-a.x)*.5,ry=(b.y-a.y)*.5;
        int n=max(16,int(ceil(6.28318530718*max(abs(rx),abs(ry))/max(1,step))));
        // Use multiples of four to include the extrema exactly.
        n=(n+3)/4*4;
        vector<Point> points;points.reserve(n+1);
        for(int i=0;i<n;i++){
            double t=i*6.28318530718/n;
            points.push_back({int(lround(x+rx*cos(t))),int(lround(y+ry*sin(t)))});
        }
        points.push_back(points.front());
        return points;
    }

void Brush::shape(Canvas& c,Point a,Point b)const{
        auto points=outline(a,b,clamp(radius,2,12));
        for(size_t i=1;i<points.size();i++)line(c,points[i-1],points[i]);
    }

void Brush::flood(Canvas& c,Point a)const{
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

Image renderStrokes(int w,int h,const Strokes& strokes){
    Image blank(w,h);fill(blank.p.begin(),blank.p.end(),0);
    Canvas scratch(move(blank));
    for(auto& stroke:strokes){
        drawStroke(scratch,*stroke);
        scratch.endPixels();
    }
    return move(scratch.im);
}

}
