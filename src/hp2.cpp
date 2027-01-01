#include "hp2.hpp"

namespace paint {

vector<Bounds> DirtyTiles::regions(int w,int h)const{
        int cols=(w+side-1)/side,rows=(h+side-1)/side;
        if(full||count*5>=cols*rows*3)return {{0,0,w-1,h-1}};
        vector<Bounds> result;
        array<int,stride> previous,next;
        previous.fill(-1);
        for(int y=0;y<rows;y++){
            next.fill(-1);
            for(int x=0;x<cols;){
                if(!bits[y*stride+x]){++x;continue;}
                int first=x++;
                while(x<cols&&bits[y*stride+x])++x;
                int l=first*side,r=min(w,x*side)-1,b=min(h,(y+1)*side)-1;
                int id=previous[first];
                if(id>=0&&result[id].r==r)result[id].b=b;
                else{
                    id=int(result.size());result.push_back({l,y*side,r,b});
                }
                next[first]=id;
            }
            previous=next;
        }
        return result;
    }

void Tile::transfer(Image& im,bool swapPixels){
        for(int j=0;j<side && y+j<im.h;j++)
            for(int i=0;i<side && x+i<im.w;i++){
                auto& a=data[j*side+i];
                auto& b=im.at(x+i,y+j);
                if(swapPixels) swap(a,b); else a=b;
            }
    }

bool validScene(const Strokes& scene){
    if(scene.size()>maxStrokes)return false;
    size_t points=0;
    int64_t work=0;
    for(auto& stroke:scene){
        auto& s=*stroke;
        if(s.points.empty()||s.points.size()>maxStrokePoints||s.radius<0||s.radius>32||
           s.alpha<1||s.alpha>255||(s.ink>>24)!=255||s.tip<Round||s.tip>Marker)return false;
        points+=s.points.size();
        Point previous=s.points.front();
        for(auto p:s.points){
            if(p.x < -8192||p.x>8192||p.y < -8192||p.y>8192)return false;
            int length=max(abs(p.x-previous.x),abs(p.y-previous.y));
            work+=int64_t(length+2*s.radius+1)*(4*s.radius+7);
            previous=p;
        }
        if(points>maxLayerPoints||work>32000000)return false;
    }
    return true;
}

void Canvas::select(int i){
        if(i==active)return;
        im.p.swap(current().pixels);active=i;im.p.swap(current().pixels);
    }

bool Canvas::insert(bool duplicate,bool editable){
        if(int(layers.size())>=limit())return false;
        Layer l;
        if(duplicate){l=current();l.pixels=im.p;l.locked=false;}
        else{
            l.pixels.resize(im.p.size(),0);
            if(editable)l.strokes=make_shared<Strokes>();
        }
        l.name="Layer "+to_string(layers.size()+1);
        layers.insert(layers.begin()+active+1,move(l));select(active+1);
        invalidate();return true;
    }

bool Canvas::drop(bool merge){
        if(layers.size()==1||current().locked)return false;
        int i=active;
        if(merge){
            if(!i||!current().visible||!layers[i-1].visible||layers[i-1].locked)return false;
            auto& below=layers[i-1];
            for(size_t j=0;j<im.p.size();j++)
                below.pixels[j]=over(over(0,below.pixels[j],below.opacity),im.p[j],current().opacity);
            below.opacity=255;below.strokes.reset();
        }
        select(i?i-1:1);layers.erase(layers.begin()+i);
        if(!i)active=0;
        invalidate();return true;
    }

void Canvas::reorder(int to){
        swap(layers[active],layers[to]);active=to;invalidate();
    }

Image Canvas::flatten(bool matte)const{
        Image result(im.w,im.h);
        for(size_t k=0;k<im.p.size();k++){
            auto v=composite(k);result.p[k]=matte?over(white,v):v;
        }
        return result;
    }

void Canvas::exchange(Change& c){
        for(auto& tile:c){
            tile.transfer(im,true);
            dirty.mark(tile.x,tile.y);
        }
    }

void Canvas::cancel(){exchange(pending);endPixels();}

}
