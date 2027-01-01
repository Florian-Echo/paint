#include "hp7.hpp"
#include "hp16.hpp"
#include <cassert>
#include <iostream>
#include <chrono>

namespace paint { void resetLoaderTexture(SDL_Renderer* renderer); }
using namespace paint;
using namespace paint::loader;
static double dist(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
int main(int argc,char** argv){
    const auto& d=design();
    assert(d.draw.total>0&&d.loop.total>0&&d.loop.closed);
    assert(dist(d.loop.at(0),d.loop.at(1))<1e-9);
    assert(dist(d.loop.at(-.00001),d.loop.at(.00001))<.005);
    assert(dist(d.draw.at(1),d.loop.at(d.junction))<1e-8);
    int inner=0,outer=0;
    for(int i=0;i<1000;i++){
        Vec p=d.loop.at(i/1000.0);double r=dist(p,{12,12});
        inner+=r<4.5;outer+=r>10;
        Vec prev=d.loop.at((i-1)/1000.0);
        assert(dist(p,prev)<d.loop.total*.001+1e-6);
        for(int k=0;k<6;k++){
            Vec a=rotate(p,k),b=rotate(p,k+1);
            assert(std::abs(dist(a,{12,12})-r)<1e-8);
            assert(std::abs(dist(a,b)-r)<1e-8); // angular separation is exactly 60 degrees
        }
    }
    assert(inner>0&&outer>0);
    assert(d.clock.front()==0&&std::abs(d.clock.back()-1)<1e-9);
    for(size_t i=1;i<d.clock.size();i++)assert(d.clock[i]>d.clock[i-1]);
    assert(frame(0,0).drawProgress==0&&frame(1850,0).drawProgress==1);
    for(int t=0;t<1850;t+=37)assert(frame(t,0).drawProgress==frame(t,1).drawProgress);
    assert(dist(d.loop.at(frame(1850,1).head),d.draw.at(1))<1e-8);
    assert(frame(1850,1).effect==0&&frame(2700,1).effect>.9999);
    for(int t=1850;t<400000;t+=23){
        auto f=frame(t,1);auto b=frame(t,0);
        assert(f.base==.65&&f.scale==1&&f.tail>=.185*.58-1e-8&&f.tail<=.185+1e-8);
        assert(b.scale>=.975-1e-8&&b.scale<=1.025+1e-8);
        assert(f.head>=0&&f.head<1&&f.effect>=0&&f.effect<=1);
    }
    auto p=frame(4321,1),q=frame(4321+1000*1000/.315,1);
    assert(dist(d.loop.at(p.head),d.loop.at(q.head))<1e-7);
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    if(argc>1&&string(argv[1])=="gles"){
        // Exercise the documented SDL2 GLES renderer with its OWN context,
        // then prove the span fallback works with the same renderer.
        SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengles2");
        SDL_Window* win=SDL_CreateWindow("Paint GLES smoke",0,0,1200,720,SDL_WINDOW_HIDDEN);
        assert(win);
        SDL_Renderer* r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);
        if(!r){std::cerr<<SDL_GetError()<<"\n";SDL_DestroyWindow(win);SDL_Quit();return 2;}
        SDL_RendererInfo info{};SDL_GetRendererInfo(r,&info);
        std::cout<<"SDL backend "<<info.name<<"\n";
        assert(string(info.name)=="opengles2"&&(info.flags&SDL_RENDERER_ACCELERATED));
        std::vector<unsigned char> pixels(1200u*720u*4);
        auto read=[&](int t,bool fallback) {
            string backend=drawLoader(r,t,1,true,fallback);std::cout<<backend<<"\n";
            assert(backend.find("draw failed")==string::npos);
            if(!fallback)assert(backend.find("SDL mesh")!=string::npos);
            else assert(backend.find("SDL span fallback + cached C")!=string::npos);
            assert(SDL_RenderReadPixels(r,nullptr,SDL_PIXELFORMAT_ARGB8888,pixels.data(),1200*4)==0);
            SDL_RenderPresent(r);
            return crc(string(reinterpret_cast<char*>(pixels.data()),pixels.size()),0,pixels.size());
        };
        auto a=read(3200,false),b=read(3700,false),c=read(3200,true),e=read(3700,true);
        assert(a!=b&&c!=e);
        resetLoaderTexture(r);SDL_DestroyRenderer(r);SDL_DestroyWindow(win);SDL_Quit();
        std::cout<<"PASS same-context SDL GLES mesh and fallback readback\n";return 0;
    }
    SDL_Surface* screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    assert(screen);
    App app; app.ren=SDL_CreateSoftwareRenderer(screen);assert(app.ren);
    app.init(false);app.c=Canvas(Image(320,200));app.dir="./";
    auto hash=[&](Uint32 t,int variant,bool fallback){
        string backend=drawLoader(app.ren,t,variant,true,fallback);
        assert(backend.find("draw failed")==string::npos);
        if(fallback){
            assert(backend.find("SDL span fallback")!=string::npos);
            if(variant==1&&t>1850)assert(backend.find("cached C")!=string::npos);
        }
        SDL_RenderPresent(app.ren);
        return crc(string(static_cast<const char*>(screen->pixels),screen->pitch*screen->h),0,screen->pitch*screen->h);
    };
    for(bool fallback:{false,true}){
        auto a=hash(800,0,fallback);assert(a==hash(800,1,fallback));
        auto b=hash(1850,0,fallback);assert(a!=b&&b==hash(1850,1,fallback));
        // The static 65% emblem has a fully covered interior and multiple
        // edge coverage levels, rather than binary pixels at the silhouette.
        std::array<bool,256> shades{};
        unsigned basePixels=0;
        for(int y=130;y<500;++y){
            auto line=reinterpret_cast<const uint32_t*>(static_cast<const char*>(screen->pixels)+y*screen->pitch);
            for(int x=420;x<780;++x){
                unsigned red=(line[x]>>16)&255;
                if(red>=20&&red<=160)shades[red]=true;
                if(red>=164&&red<=167)++basePixels;
            }
        }
        int distinct=0;for(bool found:shades)distinct+=found;
        std::cout<<"AA edge levels "<<distinct<<" base pixels "<<basePixels<<"\n";
        assert(distinct>=3&&basePixels>1000);
        assert(hash(2600,0,fallback)!=hash(3500,0,fallback));
        assert(hash(2900,1,fallback)!=hash(3400,1,fallback));
        assert(hash(3300,1,fallback)==hash(3300,1,fallback));
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<40;i++)hash(3000+i*43,1,fallback);
        auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        assert(elapsed<20000); // coarse runaway guard, not a tablet perf claim
        std::cout<<(fallback?"Forced span":"Auto backend")<<" 40 frames "<<elapsed<<" ms\n";
        if(argc>1){
            hash(1850,1,fallback);
            SDL_SaveBMP(screen,fallback?"base-span.bmp":"base-auto.bmp");
            hash(3310,1,fallback);
            SDL_SaveBMP(screen,fallback?"flow-span.bmp":"flow-auto.bmp");
        }
    }
    // Device reset and renderer recreation must not reuse a stale SDL texture.
    auto cached=hash(3456,1,true);
    resetLoaderTexture(app.ren);
    assert(hash(3456,1,true)==cached);
    app.menu=3;app.c.set(20,20,0xffab2345);app.c.endPixels();
    auto original=app.c.im.p;auto tool=app.brush.tool;
    app.status="unchanged";app.autoPending=true;app.edited=true;
    app.render();app.press(500,557);app.release();assert(app.animationPreview);
    // The preview cannot start a worker, draw, alter zoom/history or autosave.
    app.render();app.press(400,300);app.motion(600,300);app.release();
    app.action(34,true);assert(!app.busy());
    app.autosave();assert(app.autoPending);
    assert(app.c.im.p==original&&app.brush.tool==tool&&app.status=="unchanged");
    app.press(440,555);assert(app.previewVariant==1);
    app.press(600,555);assert(app.animationPreview);
    app.press(560,616);assert(app.forceLoaderFallback);
    app.render();assert(app.loaderBackend.find("SDL span fallback")!=string::npos);
    app.press(900,555);assert(!app.animationPreview&&app.menu==3);
    assert(app.c.im.p==original&&app.autoPending&&app.edited&&app.status=="unchanged");
    app.autoPending=false;app.close();resetLoaderTexture(app.ren);SDL_DestroyRenderer(app.ren);SDL_FreeSurface(screen);SDL_Quit();
    std::cout<<"PASS geometry, closure, synchronized timing, 65% baseline, two render paths, preview controls, canvas isolation\n";
}
