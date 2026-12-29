#pragma once
#include "hp6.hpp"
#if __has_include(<SDL2/SDL_ttf.h>)
#include <SDL2/SDL_ttf.h>
#define PAINT_TTF 1
#endif
namespace paint {
struct Button {SDL_Rect r;string title;int action;Color bg,fg;};
struct App {
    SDL_Renderer* ren=nullptr;
    SDL_Texture* tex=nullptr;
#ifdef PAINT_TTF
    TTF_Font* font=nullptr;
#endif
    Canvas c;
    Brush brush;
    History history;
    vector<Button> buttons;
    SDL_Rect area{114,76,858,624};
    float zoom=1,dx=0,dy=0;
    bool down=false,dark=false,edited=false,refresh=true,autoPending=false;
    int menu=0,slot=1,pendingAction=0,slider=-1;
    int newW=1920,newH=1080;
    Point anchor{},last{},mouse{};
    struct Finger {SDL_TouchID device;SDL_FingerID id;Point p;};
    vector<Finger> fingers;
    Point touchStart{};
    bool touchStarted=false,ignoreTouch=false,pinching=false;
    Uint32 changed=0;
    string dir,status="Ready";
    Color paper,fg,bg,accent=0xff385bc9;
    void init(bool probe=true){
#ifdef PAINT_TTF
        if(TTF_Init()==0)
            for(auto p:{"/system/fonts/Roboto-Regular.ttf","/system/fonts/RobotoStatic-Regular.ttf",
                        "/system/fonts/NotoSans-Regular.ttf","/sdcard/Roboto-Regular.ttf",
                        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"})
                if((font=TTF_OpenFont(p,21)))break;
#endif
        char* pref=SDL_GetPrefPath("Lumen","Paint");
        if(pref){dir=pref;SDL_free(pref);}
#ifdef __ANDROID__
        string check="/sdcard/Download/.paint-check-"+to_string(SDL_GetPerformanceCounter());
        if(probe&&saveFile(check,"ok")){
            remove(check.c_str());
            dir="/sdcard/Download/";
        }
#endif
        if(probe&&ifstream(dir+"Paint-auto.paint").good()){status="Recovery available in Files";menu=2;}
        if(!zlibApi.pack||!zlibApi.unpack)status="No zlib - use BMP";
        SDL_Log("Paint directory: %s",dir.c_str());
    }
    void color(Color v){SDL_SetRenderDrawColor(ren,v>>16,v>>8,v,255);}
    void rect(SDL_Rect r,Color v){color(v);SDL_RenderFillRect(ren,&r);}
    void label(SDL_Rect r,string s,Color v){
#ifdef PAINT_TTF
        if(font){
            SDL_Color col{Uint8(v>>16),Uint8(v>>8),Uint8(v),255};
            auto surf=TTF_RenderUTF8_Blended(font,s.c_str(),col);
            if(!surf)return;
            auto t=SDL_CreateTextureFromSurface(ren,surf);
            float k=min({1.f,float(r.w-6)/surf->w,float(r.h-4)/surf->h});
            int w=int(k*surf->w),h=int(k*surf->h);
            SDL_Rect d{r.x+(r.w-w)/2,r.y+(r.h-h)/2,w,h};
            if(t){SDL_RenderCopy(ren,t,nullptr,&d);SDL_DestroyTexture(t);}
            SDL_FreeSurface(surf);return;
        }
#endif
        // Small built-in alphabet for systems without accessible fonts.
        static const unsigned short glyph[]={
            0x7b6f,0x2c97,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
            0x2bed,0x6bae,0x7927,0x6b6e,0x79a7,0x79a4,0x796f,0x5bed,0x7497,0x124e,
            0x5bad,0x4927,0x5fed,0x5fed,0x7b6f,0x7be4,0x7b7b,0x6bad,0x79cf,0x7492,
            0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
        int k=max(1,min(3,r.w/int(4*s.size()+1))),x=r.x+(r.w-4*k*int(s.size()))/2;
        for(char ch:s){
            if(ch>='a'&&ch<='z')ch-=32;
            int a=ch>='0'&&ch<='9'?glyph[ch-'0']:ch>='A'&&ch<='Z'?glyph[ch-'A'+10]:
                ch=='%'?0x52a5:ch=='+'?0x5d0:ch=='-'?0x1c0:ch=='.'?2:ch=='/'?0x12a4:0;
            for(int i=0;i<15;i++)if(a&(1<<(14-i)))
                rect({x+i%3*k,r.y+r.h/2-5*k/2+i/3*k,k,k},v);
            x+=4*k;
        }
    }
    void btn(int x,int y,int w,string text,int id,bool active=false,int height=50){
        buttons.push_back({{x,y,w,height},text,id,active?accent:paper,active?white:fg});
    }
    SDL_Rect view(){
        float s=min((area.w-24.f)/c.im.w,(area.h-24.f)/c.im.h)*zoom;
        int w=max(1,int(c.im.w*s)),h=max(1,int(c.im.h*s));
        dx=clamp(dx,-w*.5f,w*.5f);dy=clamp(dy,-h*.5f,h*.5f);
        return {area.x+(area.w-w)/2+int(dx),area.y+(area.h-h)/2+int(dy),w,h};
    }
    Point pixel(int x,int y){
        auto d=view();
        return {clamp((x-d.x)*c.im.w/d.w,0,c.im.w-1),
                clamp((y-d.y)*c.im.h/d.h,0,c.im.h-1)};
    }
    bool geometric()const{return brush.tool==Line||brush.tool==Box||brush.tool==Oval;}
    bool inArea(Point p)const{
        return p.x>=area.x&&p.y>=area.y&&p.x<area.x+area.w&&p.y<area.y+area.h;
    }
    void preview(SDL_Rect d){
        if(!down||!geometric())return;
        SDL_Rect clip;
        if(!SDL_IntersectRect(&d,&area,&clip))return;
        SDL_RenderSetClipRect(ren,&clip);
        double scale=double(d.w)/c.im.w;
        auto points=brush.outline(anchor,last,max(1,int(4/scale)));
        vector<SDL_Point> screen;screen.reserve(points.size());
        for(auto p:points)screen.push_back({d.x+int(p.x*scale),d.y+int(double(p.y)*d.h/c.im.h)});
        color(brush.ink);
        // A bounded display-only outline keeps even zoomed previews inexpensive.
        int r=clamp(int(brush.radius*scale),0,5);
        for(int i=-r;i<=r;i++){
            for(auto& p:screen)p.x+=i;
            SDL_RenderDrawLines(ren,screen.data(),screen.size());
            for(auto& p:screen){p.x-=i;p.y+=i;}
            SDL_RenderDrawLines(ren,screen.data(),screen.size());
            for(auto& p:screen)p.y-=i;
        }
    }
    void render(){
        paper=dark?0xff293349:white;fg=dark?white:black;bg=dark?0xff121b2c:0xffedf1f8;
        color(bg);SDL_RenderClear(ren);buttons.clear();
        rect(area,dark?0xff080f1d:0xffd5ddeb);
        if(!tex){
            tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,c.im.w,c.im.h);
            c.invalidate();
        }
        if(!tex)status="Texture error";
        if(tex&&!c.dirty.empty()){
            auto b=c.dirty;SDL_Rect r{b.l,b.t,b.r-b.l+1,b.b-b.t+1};
            if(SDL_UpdateTexture(tex,&r,&c.im.at(b.l,b.t),c.im.w*4)==0)c.dirty={};
            else status="Upload failed";
        }
        auto d=view();SDL_RenderSetClipRect(ren,&area);
        if(tex)SDL_RenderCopy(ren,tex,nullptr,&d);
        preview(d);
        SDL_RenderSetClipRect(ren,nullptr);
        label({6,8,104,52},"PAINT",dark?white:accent);
        btn(114,10,90,"New",10);btn(210,10,90,"Files",11);
        btn(306,10,90,"Code",12);btn(410,10,80,"Undo",13);
        btn(496,10,80,"Redo",14);btn(590,10,56,"-",15);
        btn(652,10,108,"Fit "+to_string(int(zoom*100))+"%",16);
        btn(766,10,56,"+",17);btn(830,10,90,dark?"Light":"Dark",18);
        label({926,10,266,50},status,fg);
        const char* names[]={"Pen","Eraser","Fill","Pick","Line","Rect","Oval","Move"};
        for(int i=0;i<8;i++)btn(8,76+i*77,96,names[i],i,brush.tool==i,68);
        label({982,74,210,38},to_string(c.im.w)+" x "+to_string(c.im.h),fg);
        rect({987,118,198,54},brush.ink);
        for(int i=0;i<5;i++){
            int value=i==3?brush.radius:i==4?brush.alpha:(brush.ink>>(16-i*8))&255;
            string name=vector<string>{"Red","Green","Blue","Radius","Opacity"}[i];
            int y=178+i*73;
            label({990,y,190,32},name+" "+to_string(i==4?int(round(value*100./255)):value)+(i==4?"%":""),fg);
            rect({994,y+46,180,6},dark?0xff52627a:0xffccd5e4);
            int x=994+180*value/(i==3?32:255);
            rect({994,y+46,x-994,6},accent);rect({x-7,y+36,14,26},accent);
        }
        static Color swatches[]={black,white,0xffe36b76,0xfff39b54,0xffefcb51,0xff55af87,
            0xff59bad1,0xff346acf,0xff835dcc,0xffdf83b4,0xff91614c,0xff8993a3};
        for(int i=0;i<12;i++)buttons.push_back({{986+i%4*51,547+i/4*51,46,46},"",100+i,swatches[i],fg});
        if(menu){
            buttons.clear();
            rect({252,124,696,478},dark?0xff192236:0xffe7ecf5);
            btn(842,137,88,"Close",19);
            if(menu==1){
                label({280,138,500,48},"New canvas",fg);
                for(int i=0;i<3;i++)btn(279+i*215,204,207,vector<string>{"1280 x 800","1920 x 1080","2560 x 1440"}[i],20+i);
                btn(290,292,80,"-64",23);btn(830,292,80,"+64",24);
                btn(290,370,80,"-64",25);btn(830,370,80,"+64",26);
                label({380,292,440,50},"Width  "+to_string(newW),fg);
                label({380,370,440,50},"Height  "+to_string(newH),fg);
                btn(290,492,190,"Rotate",27);
                btn(590,492,310,valid(newW,newH)?"Create":"Too many pixels",28,valid(newW,newH));
            }else if(menu==2){
                label({270,138,550,48},"Paint-"+to_string(slot)+"   /   Files",fg);
                btn(286,205,75,"-",30);btn(370,205,150,"Slot "+to_string(slot),31);btn(530,205,75,"+",32);
                btn(621,205,290,"Recover autosave",33);
                for(int i=0;i<3;i++){
                    string ext=vector<string>{"Project","PNG","BMP"}[i];
                    btn(286,279+i*68,306,"Save "+ext,34+i,true);
                    btn(604,279+i*68,307,"Open "+ext,37+i);
                }
                label({265,499,668,76},dir.empty()?".":dir,fg);
            }else if(menu==3){
                label({270,138,550,48},"Share a code",fg);
                btn(290,215,300,"Copy image",40,true);btn(610,215,300,"Copy project",41,true);
                btn(290,285,620,"Paste code from clipboard",42);
                btn(290,355,300,"Save image code",43);btn(610,355,300,"Open image code",44);
                label({275,430,650,46},"Paint-"+to_string(slot)+".txt   /   change slot in Files",fg);
                label({275,485,650,48},"For long codes, share the file instead.",fg);
            }else{
                label({275,244,650,64},(pendingAction>=34&&pendingAction<=36)||pendingAction==43?
                    "Overwrite this file?":"Replace the current drawing?",fg);
                btn(325,400,245,"Cancel",19);btn(630,400,245,"Confirm",50,true);
            }
        }
        for(auto& b:buttons){rect(b.r,b.bg);if(!b.title.empty())label(b.r,b.title,b.fg);}
        SDL_RenderPresent(ren);refresh=false;
    }
    void mark(){
        edited=autoPending=true;changed=SDL_GetTicks();status="Editing";
    }
    void autosave(){
        if(!autoPending||down)return;
        bool saved=saveFile(dir+"Paint-auto.paint",encode(c.im,&brush));
        status=saved?"Autosaved":"Autosave failed";
        autoPending=false;refresh=true;
    }
    void action(int id,bool confirmed=false){
        if(id<8){brush.tool=Tool(id);return;}
        if(id==10||id==11||id==12){menu=id-9;return;}
        if(id==13||id==14){
            if(!(id==13?history.back:history.forward).empty()){
                history.step(c,id==14);mark();
            }
            return;
        }
        if(id==15||id==17){
            float old=zoom;zoom=clamp(zoom*(id==15?.8f:1.25f),.25f,16.f);
            dx*=zoom/old;dy*=zoom/old;return;
        }
        if(id==16){zoom=1;dx=dy=0;return;}
        if(id==18){dark=!dark;return;}
        if(id==19){menu=0;return;}
        if(id>=20&&id<=22){
            newW=array<int,3>{1280,1920,2560}[id-20];
            newH=array<int,3>{800,1080,1440}[id-20];return;
        }
        if(id>=23&&id<=26){
            int& n=id<25?newW:newH;n=clamp(n+(id%2?-64:64),64,2560);return;
        }
        if(id==27){swap(newW,newH);return;}
        if(id==28&&!valid(newW,newH))return;
        if(id>=30&&id<=32){slot=clamp(slot+id-31,1,99);return;}
        if(id==50){action(pendingAction,true);return;}
        string path=dir+"Paint-"+to_string(slot);
        if(id==33)path=dir+"Paint-auto.paint";
        else if(id==43||id==44)path+=".txt";
        else if(id>=34&&id<=39)path+=array<string,3>{".paint",".png",".bmp"}[(id-34)%3];
        bool saving=(id>=34&&id<=36)||id==43;
        bool copying=id==40||id==41;
        if(!confirmed&&((saving&&ifstream(path).good())||(!saving&&!copying&&edited))){
            menu=4;pendingAction=id;return;
        }
        menu=0;
        if(saving){
            bool ok=id==36?bmp(path,c.im,true):
                saveFile(path,id==35?png(c.im):encode(c.im,id==34?&brush:nullptr));
            if(ok&&id==34)edited=false;
            status=ok?"Saved slot "+to_string(slot):"Save failed";return;
        }
        if(copying){
            auto s=encode(c.im,id==41?&brush:nullptr);
            if(s.size()>400000){status="Too long - use file";return;}
            status=!s.empty()&&SDL_SetClipboardText(s.c_str())==0?"Copied":"Copy failed";return;
        }
        Image im(1,1);
        bool ok=false;
        if(id==28){im=Image(newW,newH);ok=true;}
        if(id==39)ok=bmp(path,im,false);
        if(id==38)ok=unpng(readFile(path),im);
        if(id==37||id==33||id==44)ok=decode(readFile(path),im,brush);
        if(id==42){
            char* s=SDL_GetClipboardText();
            if(s){if(strlen(s)<=20*1024*1024)ok=decode(s,im,brush);SDL_free(s);}
        }
        if(!ok){status="Cannot open / invalid";return;}
        history=History();c=Canvas(move(im));
        SDL_DestroyTexture(tex);tex=nullptr;
        action(16);edited=id!=37&&id!=28;autoPending=false;
        status=id==28?"New canvas":"Opened";
    }
    void adjust(int x){
        int n=clamp(x-994,0,180);
        if(slider==3)brush.radius=(n*32+90)/180;
        else if(slider==4)brush.alpha=max(1,(n*255+90)/180);
        else{
            int shift=16-slider*8;
            brush.ink=(brush.ink&~(255u<<shift))|(((n*255+90)/180)<<shift);
        }
    }
    void press(int x,int y){
        refresh=true;
        SDL_Point pt{x,y};
        for(auto& b:buttons)if(SDL_PointInRect(&pt,&b.r)){
            if(b.action>=100){brush.ink=b.bg;if(brush.tool==Erase)brush.tool=Pen;}
            else action(b.action);
            return;
        }
        if(menu)return;
        if(x>=980&&y>=178&&y<543){slider=(y-178)/73;adjust(x);return;}
        auto d=view();
        if(!SDL_PointInRect(&pt,&area)||!SDL_PointInRect(&pt,&d))return;
        last=anchor=pixel(x,y);mouse={x,y};
        if(brush.tool==Pick){brush.ink=c.im.at(last.x,last.y);brush.tool=Pen;return;}
        if(brush.tool==Fill){brush.flood(c,last);history.commit(c);mark();return;}
        down=true;
        if(brush.tool==Pen||brush.tool==Erase)brush.stamp(c,last.x,last.y);
    }
    void motion(int x,int y){
        if(slider>=0){adjust(x);refresh=true;return;}
        if(!down)return;
        refresh=true;
        Point p=pixel(x,y);
        if(brush.tool==Pan){dx+=x-mouse.x;dy+=y-mouse.y;mouse={x,y};}
        else if(brush.tool==Pen||brush.tool==Erase)brush.line(c,last,p);
        last=p;
    }
    void release(){
        slider=-1;
        if(down&&brush.tool!=Pan){
            if(geometric())brush.shape(c,anchor,last);
            history.commit(c);mark();
        }
        down=false;refresh=true;
    }
    void cancelInput(){
        if(!c.pending.empty())c.cancel();
        down=false;slider=-1;touchStarted=false;refresh=true;
    }
    void resetTouch(){
        cancelInput();fingers.clear();pinching=false;ignoreTouch=false;
    }
    void pinch(Point a,Point b,Point A,Point B){
        float before=hypot(float(a.x-b.x),float(a.y-b.y));
        float after=hypot(float(A.x-B.x),float(A.y-B.y));
        float old=zoom;
        if(before>=8&&after>=8)zoom=clamp(zoom*after/before,.25f,16.f);
        float k=zoom/old,cx=area.x+area.w*.5f,cy=area.y+area.h*.5f;
        float mx=(a.x+b.x)*.5f,my=(a.y+b.y)*.5f;
        float nx=(A.x+B.x)*.5f,ny=(A.y+B.y)*.5f;
        dx=dx*k+(mx-cx)*(1-k)+(nx-mx);
        dy=dy*k+(my-cy)*(1-k)+(ny-my);
        view();refresh=true;
    }
    void touch(const SDL_TouchFingerEvent& e){
#ifdef SDL_MOUSE_TOUCHID
        if(e.touchId==SDL_MOUSE_TOUCHID)return;
#endif
        // SDL logical-size rendering normalizes finger coordinates to the viewport.
        Point p{clamp(int(e.x*1200),0,1199),clamp(int(e.y*720),0,719)};
        auto it=find_if(fingers.begin(),fingers.end(),[&](const Finger& f){
            return f.device==e.touchId&&f.id==e.fingerId;
        });
        if(e.type==SDL_FINGERDOWN){
            if(it!=fingers.end())return;
            fingers.push_back({e.touchId,e.fingerId,p});
            if(fingers.size()==1){
                touchStart=p;touchStarted=false;ignoreTouch=false;pinching=false;
            }else{
                cancelInput();
                ignoreTouch=true;
                pinching=fingers.size()==2&&!menu&&inArea(fingers[0].p)&&inArea(fingers[1].p);
            }
            return;
        }
        if(it==fingers.end())return;
        if(e.type==SDL_FINGERMOTION){
            if(pinching&&fingers.size()==2){
                Point a=fingers[0].p,b=fingers[1].p;
                it->p=p;
                pinch(a,b,fingers[0].p,fingers[1].p);
            }else{
                it->p=p;
                if(!ignoreTouch&&fingers.size()==1){
                    if(!touchStarted){
                        // Fill and color pick wait for finger-up, so pinching cannot trigger them.
                        if(!menu&&inArea(touchStart)&&(brush.tool==Fill||brush.tool==Pick))return;
                        press(touchStart.x,touchStart.y);touchStarted=true;
                    }
                    motion(p.x,p.y);
                }
            }
        }else if(e.type==SDL_FINGERUP){
            if(!ignoreTouch&&fingers.size()==1){
                if(!touchStarted)press(touchStart.x,touchStart.y);
                if(touchStarted)motion(p.x,p.y);
                release();
            }
            fingers.erase(it);
            pinching=false;
            if(fingers.empty()){ignoreTouch=false;touchStarted=false;}
        }
    }
    void close(){
        release();autosave();
#ifdef PAINT_TTF
        if(font)TTF_CloseFont(font);
        if(TTF_WasInit())TTF_Quit();
#endif
        SDL_DestroyTexture(tex);
    }
};
}
