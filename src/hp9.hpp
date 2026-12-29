#pragma once
#include "hp8.hpp"
namespace paint {
enum SelectShape { SelectBox, SelectEllipse, SelectLasso };
enum Edit { MoveSelection, RotateSelection, FlipHorizontal, FlipVertical,
            EnlargeSelection, ShrinkSelection, DeleteSelection, PasteSelection };
struct Mask {
    int x=0,y=0,w=0,h=0;
    vector<unsigned char> bits;
    bool contains(int px,int py)const{
        int u=px-x,v=py-y;
        return u>=0&&v>=0&&u<w&&v<h&&bits[v*w+u];
    }
    bool empty()const{return bits.empty()||none_of(bits.begin(),bits.end(),[](auto v){return v;});}
};
inline Mask selectionMask(SelectShape shape,Point a,Point b,const vector<Point>& path){
    int l=min(a.x,b.x),t=min(a.y,b.y),r=max(a.x,b.x),bottom=max(a.y,b.y);
    if(shape==SelectLasso){
        if(path.size()<3)return {};
        for(auto p:path){l=min(l,p.x);r=max(r,p.x);t=min(t,p.y);bottom=max(bottom,p.y);}
    }
    Mask m{l,t,r-l+1,bottom-t+1,{}};
    m.bits.resize(size_t(m.w)*m.h,shape==SelectBox);
    for(int y=0;y<m.h&&shape!=SelectBox;y++){
        if(shape==SelectEllipse){
            double dy=(2*y+1.0-m.h)/m.h;
            for(int x=0;x<m.w;x++){
                double dx=(2*x+1.0-m.w)/m.w;
                m.bits[y*m.w+x]=dx*dx+dy*dy<=1;
            }
            continue;
        }
        vector<double> crossings;
        double cy=t+y+.5;
        for(size_t i=0,j=path.size()-1;i<path.size();j=i++){
            auto p=path[i],q=path[j];
            if((p.y>cy)!=(q.y>cy))
                crossings.push_back(p.x+(cy-p.y)*(q.x-p.x)/(q.y-p.y));
        }
        sort(crossings.begin(),crossings.end());
        for(size_t i=1;i<crossings.size();i+=2){
            int from=clamp(int(ceil(crossings[i-1]-l-.5)),0,m.w);
            int to=clamp(int(ceil(crossings[i]-l-.5)),0,m.w);
            fill(m.bits.begin()+y*m.w+from,m.bits.begin()+y*m.w+to,1);
        }
    }
    return m;
}
struct StrokeProbe {
    const Image& im;
    const Mask& mask;
    bool hit=false,outside=false;
    void put(int x,int y,Color,int alpha,bool){
        if(!alpha||!im.inside(x,y))return;
        if(mask.contains(x,y))hit=true;
        else outside=true;
    }
};
inline Bounds strokeBounds(const Stroke& s){
    Bounds b;
    b.l=b.t=10000;
    b.r=b.b=-10000;
    for(auto p:s.points){
        b.include(p.x-s.radius,p.y-s.radius);
        b.include(p.x+s.radius,p.y+s.radius);
    }
    return b;
}
inline vector<size_t> selectStrokes(const Canvas& c,const Mask& mask,bool inside,bool tap){
    vector<size_t> selected;
    auto& strokes=c.layers[c.active].strokes;
    if(!strokes||mask.empty())return selected;
    for(size_t i=strokes->size();i>0;--i){
        auto& stroke=*(*strokes)[i-1];auto b=strokeBounds(stroke);
        if(b.r<mask.x||b.b<mask.y||b.l>=mask.x+mask.w||b.t>=mask.y+mask.h)continue;
        StrokeProbe probe{c.im,mask};
        drawStroke(probe,stroke);
        if(probe.hit&&(!inside||!probe.outside)){
            selected.push_back(i-1);
            if(tap)break;
        }
    }
    reverse(selected.begin(),selected.end());
    return selected;
}
struct Transform {
    Edit edit;
    int w,h,dx=0,dy=0;
    int width()const{
        if(edit==RotateSelection)return h;
        if(edit==EnlargeSelection)return 2*w;
        return edit==ShrinkSelection?(w+1)/2:w;
    }
    int height()const{
        if(edit==RotateSelection)return w;
        if(edit==EnlargeSelection)return 2*h;
        return edit==ShrinkSelection?(h+1)/2:h;
    }
    Point apply(Point p)const{
        switch(edit){
            case RotateSelection:return {h-1-p.y,p.x};
            case FlipHorizontal:return {w-1-p.x,p.y};
            case FlipVertical:return {p.x,h-1-p.y};
            case EnlargeSelection:return {p.x*2,p.y*2};
            case ShrinkSelection:return {int(lround(p.x*.5)),int(lround(p.y*.5))};
            default:return p;
        }
    }
    Point source(int x,int y)const{
        switch(edit){
            case RotateSelection:return {y,h-1-x};
            case FlipHorizontal:return {w-1-x,y};
            case FlipVertical:return {x,h-1-y};
            case EnlargeSelection:return {x/2,y/2};
            case ShrinkSelection:return {x*2,y*2};
            default:return {x,y};
        }
    }
};
struct PixelClip {
    Mask mask;
    vector<Color> pixels;
};
inline PixelClip copyPixels(Canvas& c,const Mask& mask){
    PixelClip clip{mask,vector<Color>(mask.bits.size(),0)};
    for(int y=0;y<mask.h;y++)for(int x=0;x<mask.w;x++){
        size_t i=size_t(y)*mask.w+x;
        if(mask.bits[i]&&c.im.inside(mask.x+x,mask.y+y))clip.pixels[i]=c.im.at(mask.x+x,mask.y+y);
    }
    return clip;
}
inline void erasePixels(Canvas& c,const Mask& mask){
    for(int y=0;y<mask.h;y++)for(int x=0;x<mask.w;x++)
        if(mask.bits[y*mask.w+x])c.set(mask.x+x,mask.y+y,0);
}
inline Mask pastePixels(Canvas& c,const PixelClip& clip,const Transform& change,bool replace){
    auto& m=clip.mask;
    int l=m.x+change.dx,t=m.y+change.dy;
    Mask result;
    result.x=max(0,l);result.y=max(0,t);
    result.w=min(c.im.w,l+change.width())-result.x;
    result.h=min(c.im.h,t+change.height())-result.y;
    if(result.w<=0||result.h<=0)return {};
    result.bits.resize(size_t(result.w)*result.h,0);
    for(int y=0;y<result.h;y++)for(int x=0;x<result.w;x++){
        int px=result.x+x,py=result.y+y;
        auto p=change.source(px-l,py-t);
        if(!m.contains(m.x+p.x,m.y+p.y))continue;
        result.bits[y*result.w+x]=1;
        Color ink=clip.pixels[p.y*m.w+p.x];
        c.set(px,py,replace?ink:over(c.im.at(px,py),ink));
    }
    return result;
}
inline Bounds selectionBounds(const Strokes& strokes,const vector<size_t>& ids){
    Bounds b;
    b.l=b.t=10000;b.r=b.b=-10000;
    for(auto i:ids){
        auto one=strokeBounds(*strokes[i]);
        b.include(one.l,one.t);b.include(one.r,one.b);
    }
    return b;
}
inline shared_ptr<const Stroke> transformStroke(const Stroke& old,Bounds box,const Transform& change){
    auto s=make_shared<Stroke>(old);
    if(change.edit==EnlargeSelection)s->radius=min(32,s->radius*2);
    if(change.edit==ShrinkSelection)s->radius=(s->radius+1)/2;
    for(auto& p:s->points){
        p=change.apply({p.x-box.l,p.y-box.t});
        p.x+=box.l+change.dx;p.y+=box.t+change.dy;
    }
    return s;
}
inline bool replaceStrokes(Canvas& c,History& history,shared_ptr<Strokes> next){
    if(!validScene(*next))return false;
    auto layer=renderStrokes(c.im.w,c.im.h,*next);
    for(int y=0;y<c.im.h;y++)for(int x=0;x<c.im.w;x++)c.set(x,y,layer.at(x,y));
    auto previous=c.current().strokes;
    c.current().strokes=move(next);
    history.commit(c,move(previous));
    return true;
}
}
