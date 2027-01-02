#include "hp7.hpp"
#ifdef PAINT_TEST_CENTER
#include "test_center_ui.hpp"
#endif
#ifdef __ANDROID__
#include <sys/stat.h>
#endif
#ifdef PAINT_TTF
#if __has_include(<SDL2/SDL_ttf.h>)
#include <SDL2/SDL_ttf.h>
#else
#include <SDL_ttf.h>
#endif
#endif

namespace paint {

void App::init(bool probe){
        asyncEnabled=probe;
#ifdef PAINT_TTF
        if(TTF_Init()==0)
            for(auto p:{"/system/fonts/Roboto-Regular.ttf","/system/fonts/RobotoStatic-Regular.ttf",
                        "/system/fonts/NotoSans-Regular.ttf","/sdcard/Roboto-Regular.ttf",
                        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"})
                if((font=TTF_OpenFont(p,21)))break;
#endif
#ifdef __ANDROID__
        // Keep source and user artwork separate. Never silently choose the source directory.
        dir="/sdcard/Download/paint/prebuilt-preview/";
        bool directoryOK=true;
        if(probe){
            mkdir("/sdcard/Download/paint",0755);
            mkdir("/sdcard/Download/paint/prebuilt-preview",0755); // safe when directory already exists
            string check=dir+".paint-check-"+to_string(SDL_GetPerformanceCounter());
            directoryOK=saveFile(check,"ok");
            if(directoryOK)remove(check.c_str());
        }
#else
        char* pref=SDL_GetPrefPath("Lumen","Paint-prebuilt-preview");
        if(pref){dir=pref;SDL_free(pref);}
        if(dir.empty())dir="./";
#endif
        if(probe)loadFavorites();
        if(probe&&ifstream(dir+"Paint-auto.paint").good()){status="Recovery available in Files";menu=2;}
#ifdef __ANDROID__
        if(!directoryOK)status="Download/paint unavailable";
#endif
        SDL_Log("Paint directory: %s",dir.c_str());
    }

void App::color(Color v){SDL_SetRenderDrawColor(ren,v>>16,v>>8,v,255);}

void App::rect(SDL_Rect r,Color v){color(v);SDL_RenderFillRect(ren,&r);}

void App::label(SDL_Rect r,string s,Color v){
#ifdef PAINT_TTF
        if(font){
            SDL_Color col{Uint8(v>>16),Uint8(v>>8),Uint8(v),255};
            auto surf=TTF_RenderUTF8_Blended(static_cast<TTF_Font*>(font),s.c_str(),col);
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
                ch=='#'?0x5f7d:ch=='%'?0x52a5:ch=='+'?0x5d0:ch=='-'?0x1c0:ch=='.'?2:ch=='/'?0x12a4:0;
            for(int i=0;i<15;i++)if(a&(1<<(14-i)))
                rect({x+i%3*k,r.y+r.h/2-5*k/2+i/3*k,k,k},v);
            x+=4*k;
        }
    }

void App::btn(int x,int y,int w,string text,int id,bool active,int height){
        buttons.push_back({{x,y,w,height},text,id,active?accent:paper,active?white:fg});
    }

SDL_Rect App::view(){
        float s=min((area.w-24.f)/c.im.w,(area.h-24.f)/c.im.h)*zoom;
        int w=max(1,int(c.im.w*s)),h=max(1,int(c.im.h*s));
        dx=clamp(dx,-w*.5f,w*.5f);dy=clamp(dy,-h*.5f,h*.5f);
        return {area.x+(area.w-w)/2+int(dx),area.y+(area.h-h)/2+int(dy),w,h};
    }

Point App::pixel(int x,int y){
        auto d=view();
        return {clamp((x-d.x)*c.im.w/d.w,0,c.im.w-1),
                clamp((y-d.y)*c.im.h/d.h,0,c.im.h-1)};
    }

bool App::geometric()const{return brush.tool==Line||brush.tool==Box||brush.tool==Oval;}

bool App::inArea(Point p)const{
        return p.x>=area.x&&p.y>=area.y&&p.x<area.x+area.w&&p.y<area.y+area.h;
    }

void App::preview(SDL_Rect d){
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

void App::render(){
        if(busy()){renderLoading();return;}
        if(animationPreview){renderAnimationPreview();return;}
        paper=dark?0xff293349:white;fg=dark?white:black;bg=dark?0xff121b2c:0xffedf1f8;
        color(bg);SDL_RenderClear(ren);buttons.clear();
        rect(area,dark?0xff080f1d:0xffd5ddeb);
        if(!tex){
            cachedHue=-1;
            tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,c.im.w,c.im.h);
            c.invalidate();
        }
        if(!tex)status="Texture error";
        if(tex&&!c.dirty.empty()){
            auto regions=c.dirty.regions(c.im.w,c.im.h);
            array<const Color*,8> planes{};
            array<unsigned,8> opacity{};
            int n=0;
            for(int i=0;i<int(c.layers.size());i++)
                if(c.layers[i].visible&&c.layers[i].opacity){
                    planes[n]=c.pixels(i).data();opacity[n++]=c.layers[i].opacity;
                }
            bool uploaded=true;
            for(auto b:regions){
                SDL_Rect r{b.l,b.t,b.r-b.l+1,b.b-b.t+1};
                // An entirely opaque top visible layer already IS the output.
                // Upload its original rows without allocating a second canvas,
                // synthesizing checkerboard pixels, or compositing lower layers.
                // Never use this shortcut if even one pixel is transparent.
                bool opaque=n>0&&opacity[n-1]==255;
                const Color* top=opaque?planes[n-1]:nullptr;
                for(int j=0;opaque&&j<r.h;++j){
                    auto row=top+size_t(r.y+j)*c.im.w+r.x;
                    opaque=std::all_of(row,row+r.w,[](Color p){return (p>>24)==255;});
                }
                if(opaque){
                    if(SDL_UpdateTexture(tex,&r,top+size_t(r.y)*c.im.w+r.x,c.im.w*4)!=0){
                        uploaded=false;break;
                    }
                    continue;
                }
                display.resize(size_t(r.w)*r.h);
                for(int j=0;j<r.h;j++)for(int i=0;i<r.w;i++){
                    int x=r.x+i,y=r.y+j;
                    size_t k=size_t(y)*c.im.w+x;
                    // An opaque higher layer makes every layer underneath irrelevant.
                    int first=n-1;
                    while(first>=0&&(opacity[first]!=255||(planes[first][k]>>24)!=255))--first;
                    Color out=first<0?0:planes[first][k];
                    for(int l=first+1;l<n;l++)out=over(out,planes[l][k],opacity[l]);
                    Color bg=((x/20+y/20)&1)?0xffd4d9de:white;
                    display[j*r.w+i]=over(bg,out);
                }
                if(SDL_UpdateTexture(tex,&r,display.data(),r.w*4)!=0){uploaded=false;break;}
            }
            if(uploaded)c.dirty.clear();
            else status="Upload failed";
        }
        auto d=view();SDL_RenderSetClipRect(ren,&area);
        if(tex)SDL_RenderCopy(ren,tex,nullptr,&d);
        if(selecting)selectionPreview(d);else preview(d);
        SDL_RenderSetClipRect(ren,nullptr);
        btn(6,10,102,"Layers "+to_string(c.active+1),199,true);
        btn(114,10,90,"New",10);btn(210,10,90,"Files",11);
        btn(306,10,90,"Code",12);btn(410,10,80,"Undo",13);
        btn(496,10,80,"Redo",14);btn(590,10,56,"-",15);
        btn(652,10,108,"Fit "+to_string(int(zoom*100))+"%",16);
        btn(766,10,56,"+",17);btn(830,10,90,dark?"Light":"Dark",18);
        btn(926,10,120,"Select",120,selecting);btn(1052,10,136,"Brush",139);
        label({114,699,858,21},status,fg);
        const char* names[]={"Pen","Eraser","Fill","Pick","Line","Rect","Oval","Move"};
        for(int i=0;i<8;i++)btn(8,76+i*77,96,names[i],i,!selecting&&brush.tool==i,68);
        drawPalette();
        if(menu){
            buttons.clear();
            rect({252,124,696,478},dark?0xff192236:0xffe7ecf5);
            btn(842,137,88,"Close",19);
#ifdef PAINT_TEST_CENTER
            if(menu==10)tc::renderPanel(*this);
            else
#endif
            if(menu==8)selectionPanel();
            else if(menu==9)brushPanel();
            else if(menu==5)layerMenu();
            else if(menu==6){
                label({285,205,630,55},"Rename layer",fg);
                rect({290,275,620,65},paper);
                label({290,275,620,65},layerName+"_",fg);
                btn(285,380,180,"Clear",245);btn(485,380,180,"Cancel",241);
                btn(685,380,180,"Save",240,true);
            }else if(menu==7){
                label({270,208,660,56},pendingAction==235?"Delete this layer?":"Merge into the layer below?",fg);
                label({270,277,660,56},pendingAction==236?
                    "Merge keeps pixels and clears undo history.":"This also clears undo history.",fg);
                btn(315,393,240,"Cancel",242);btn(630,393,240,"Confirm",pendingAction==235?243:244,true);
            }else if(menu==1){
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
                label({265,497,668,43},dir.empty()?".":dir,fg);
                label({265,540,668,25},"Codec: "+lastCodec,fg);
                int z= compressionState();
                string boot=bootMs>=0?"Boot "+to_string(bootMs)+" ms / ":"";
                label({265,565,668,25},boot+"Zlib: "+(z==0?"Not loaded":z==1?"Ready":"Unavailable"),fg);
            }else if(menu==3){
                label({270,138,550,48},"Share a code",fg);
                btn(290,215,300,"Copy image",40,true);btn(610,215,300,"Copy project",41,true);
                btn(290,285,620,"Paste code from clipboard",42);
                btn(290,355,300,"Save image code",43);btn(610,355,300,"Open image code",44);
                label({275,430,650,46},"Paint-"+to_string(slot)+".txt   /   change slot in Files",fg);
                label({275,485,650,48},"For long codes, share the file instead.",fg);
#ifdef PAINT_TEST_CENTER
                btn(290,537,300,"Animation Preview",51);
                btn(610,537,300,"Test Center",57);
#else
                btn(290,537,620,"Animation Preview",51);
#endif
            }else{
                label({275,244,650,64},(pendingAction>=34&&pendingAction<=36)||pendingAction==43?
                    "Overwrite this file?":"Replace the current drawing?",fg);
                btn(325,400,245,"Cancel",19);btn(630,400,245,"Confirm",50,true);
            }
        }
        for(auto& b:buttons)drawButton(b);
        SDL_RenderPresent(ren);refresh=false;
    }

void App::mark(){
        edited=autoPending=true;changed=SDL_GetTicks();status="Editing";
    }

void App::autosave(){
        if(busy()||animationPreview||!autoPending||down)return;
        bool saved=saveFile(dir+"Paint-auto.paint",projectCode(c,brush));
        status=saved?"Autosaved":compressionState()==2?"No zlib - use BMP":"Autosave failed";
        autoPending=false;refresh=true;
    }

void App::action(int id,bool confirmed){
        if(busy())return;
#ifdef PAINT_TEST_CENTER
        if(id==57){menu=10;refresh=true;return;}
#endif
        if(animationPreview){
            if(id==52||id==53){previewVariant=id-52;previewStarted=SDL_GetTicks();}
            else if(id==54)previewStarted=SDL_GetTicks();
            else if(id==55){animationPreview=false;buttons.clear();}
            else if(id==56){forceLoaderFallback=!forceLoaderFallback;}
            refresh=true;return;
        }
        if(id==51){
            if(down)return;
            animationPreview=true;forceLoaderFallback=false;
            previewVariant=0;previewStarted=SDL_GetTicks();buttons.clear();refresh=true;
            return;
        }
        if(id<8){selecting=false;clearSelection();brush.tool=Tool(id);return;}
        if(id==10||id==11||id==12){menu=id-9;return;}
        if(id==13||id==14){
            auto& stack=id==13?history.back:history.forward;
            if(!stack.empty()){
                auto& l=c.layers[stack.back().layer];
                if(l.locked||!l.visible){status="Show / unlock layer";return;}
                history.step(c,id==14);clearSelection();mark();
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
        if(asyncEnabled&&backgroundAction(id)&&beginTask(id,path))return;
        if(saving){
            bool ok=false;
            if(id==34)ok=saveFile(path,projectCode(c,brush));
            else{
                auto flat=c.flatten(id==36);
                ok=id==36?bmp(path,flat,true):saveFile(path,id==35?png(flat):encode(flat));
            }
            if(ok&&id==34)edited=false;
            status=ok?"Saved slot "+to_string(slot):(id!=36&&compressionState()==2?"No zlib - use BMP":"Save failed");return;
        }
        if(copying){
            auto s=id==41?projectCode(c,brush):encode(c.flatten());
            if(s.size()>400000){status="Too long - use file";return;}
            status=!s.empty()&&SDL_SetClipboardText(s.c_str())==0?"Copied":compressionState()==2?"No zlib - use BMP":"Copy failed";return;
        }
        Image im(1,1);Canvas incoming(Image(1,1));
        bool ok=false;
        if(id==28){im=Image(newW,newH);ok=true;}
        if(id==39)ok=bmp(path,im,false);
        if(id==38)ok=unpng(readFile(path),im);
        auto openCode=[&](const string& code){
            if(code.compare(0,4,"PT1:")==0||code.compare(0,4,"PT2:")==0){
                status="Run paint_upgrade first";return;
            }
            ok=loadProject(code,incoming,brush);
        };
        status="Cannot open / invalid";
        if(id==37||id==33||id==44)openCode(readProject(path));
        if(id==42){
            char* s=SDL_GetClipboardText();
            if(s){if(strlen(s)<=20*1024*1024)openCode(s);SDL_free(s);}
        }
        if(!ok){
            if(id!=28&&id!=39&&compressionState()==2&&status=="Cannot open / invalid")status="No zlib - use BMP";
            return;
        }
        history=History();clearSelection();selecting=false;
        if(id==28||id==39||id==38)c=Canvas(move(im));else c=move(incoming);
        SDL_DestroyTexture(tex);tex=nullptr;
        action(16);edited=id!=37&&id!=28;autoPending=false;
        status=id==28?"New canvas":"Opened";
    }

void App::close(){
#ifdef PAINT_TEST_CENTER
        tc::shutdown();
#endif
        finishTask(true);
        animationPreview=false; // normal exit still preserves pending edits
        release();autosave();
#ifdef PAINT_TTF
        if(font)TTF_CloseFont(static_cast<TTF_Font*>(font));
        if(TTF_WasInit())TTF_Quit();
#endif
        SDL_DestroyTexture(gradient);
        SDL_DestroyTexture(tex);
    }

}
