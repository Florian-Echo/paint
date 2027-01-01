#pragma once
#include "hp9.hpp"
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
        if(probe)loadFavorites();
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
                ch=='#'?0x5f7d:ch=='%'?0x52a5:ch=='+'?0x5d0:ch=='-'?0x1c0:ch=='.'?2:ch=='/'?0x12a4:0;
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
    vector<Color> display;
    string layerName;
    bool selecting=false,dragSelection=false,insideSelection=false;
    SelectShape selectionShape=SelectBox;
    vector<Point> path;
    Mask mask;
    vector<size_t> selected;
    PixelClip pixelClipboard;
    Strokes strokeClipboard;
    void clearSelection(){
        mask={};selected.clear();path.clear();dragSelection=false;
    }
    bool hasSelection()const{
        return c.layers[c.active].strokes?!selected.empty():!mask.bits.empty();
    }
    void selectionPanel(){
        bool editable=bool(c.current().strokes);
        label({270,137,550,48},editable?"Select strokes":"Select pixels",fg);
        btn(272,191,155,"Rectangle",121,selectionShape==SelectBox);
        btn(432,191,155,"Ellipse",122,selectionShape==SelectEllipse);
        btn(592,191,155,"Lasso",123,selectionShape==SelectLasso);
        if(editable)btn(752,191,176,insideSelection?"Inside":"Touch",124,insideSelection);
        btn(272,255,155,"Move",125,hasSelection());
        btn(432,255,155,"Rotate 90",126);
        btn(592,255,155,"Flip H",127);
        btn(752,255,176,"Flip V",128);
        btn(272,319,155,"Scale 2x",129);
        btn(432,319,155,"Scale 0.5x",130);
        btn(592,319,155,"Copy",131);
        btn(752,319,176,"Cut",132);
        btn(272,383,155,"Paste",133);
        btn(432,383,155,"Delete",134);
        btn(592,383,155,"Deselect",135);
        if(editable)btn(752,383,176,"Apply brush",136);
        label({270,455,656,42},editable?"Tap a stroke or drag to select":"Drag on the active layer",fg);
    }
    void selectRegion(){
        bool tap=anchor.x==last.x&&anchor.y==last.y&&path.size()<=1;
        auto m=selectionMask(tap?SelectBox:selectionShape,anchor,last,path);
        if(c.current().strokes){
            if(tap){
                Point a{max(0,last.x-3),max(0,last.y-3)};
                Point b{min(c.im.w-1,last.x+3),min(c.im.h-1,last.y+3)};
                m=selectionMask(SelectBox,a,b,{});
            }
            selected=selectStrokes(c,m,insideSelection&&!tap,tap);
            status=to_string(selected.size())+" strokes selected";
        }else{
            if(m.empty())m={};
            mask=move(m);
            status=hasSelection()?"Pixels selected":"No pixels selected";
        }
    }
    void selectionPreview(SDL_Rect viewRect){
        if(!selecting)return;
        SDL_Rect clip;
        if(!SDL_IntersectRect(&viewRect,&area,&clip))return;
        SDL_RenderSetClipRect(ren,&clip);
        auto screen=[&](Point p){
            return SDL_Point{viewRect.x+int(double(p.x)*viewRect.w/c.im.w),
                             viewRect.y+int(double(p.y)*viewRect.h/c.im.h)};
        };
        auto outline=[&](const vector<Point>& points){
            vector<SDL_Point> vertices;
            vertices.reserve(points.size());
            for(auto p:points)vertices.push_back(screen(p));
            if(vertices.size()>1){
                color(black);SDL_RenderDrawLines(ren,vertices.data(),int(vertices.size()));
                for(auto& p:vertices)++p.x;
                color(white);SDL_RenderDrawLines(ren,vertices.data(),int(vertices.size()));
            }
        };
        auto box=[&](int l,int t,int r,int b){
            outline({{l,t},{r,t},{r,b},{l,b},{l,t}});
        };
        if(down&&!dragSelection){
            if(selectionShape==SelectLasso)outline(path);
            else if(selectionShape==SelectEllipse){
                Brush oval;oval.tool=Oval;
                outline(oval.outline(anchor,last,12));
            }else box(anchor.x,anchor.y,last.x,last.y);
            return;
        }
        int x=down&&dragSelection?last.x-anchor.x:0;
        int y=down&&dragSelection?last.y-anchor.y:0;
        if(auto& strokes=c.current().strokes;strokes&&!selected.empty()){
            for(auto i:selected){
                auto b=strokeBounds(*(*strokes)[i]);
                box(b.l+x,b.t+y,b.r+1+x,b.b+1+y);
            }
        }else if(!mask.bits.empty()){
            box(mask.x+x,mask.y+y,mask.x+mask.w+x,mask.y+mask.h+y);
        }
    }
    void applySelection(Edit edit,int dx=0,int dy=0){
        if(c.current().locked||!c.current().visible||!c.current().opacity){
            status="Check active layer";return;
        }
        if(edit!=PasteSelection&&!hasSelection()){status="Select an area first";return;}
        if(auto scene=c.current().strokes){
            auto next=make_shared<Strokes>(*scene);
            vector<size_t> pasteIds;
            if(edit==PasteSelection){
                if(strokeClipboard.empty()){status="No strokes copied";return;}
                for(auto& s:strokeClipboard){pasteIds.push_back(next->size());next->push_back(s);}
            }else if(edit==DeleteSelection){
                for(auto it=selected.rbegin();it!=selected.rend();++it)next->erase(next->begin()+*it);
            }else{
                auto b=selectionBounds(*scene,selected);
                Transform geometry{edit,b.r-b.l+1,b.b-b.t+1,dx,dy};
                for(auto i:selected)(*next)[i]=transformStroke(*(*scene)[i],b,geometry);
            }
            if(!replaceStrokes(c,history,move(next))){status="Stroke layer limit";return;}
            if(edit==PasteSelection)selected=move(pasteIds);
            if(edit==DeleteSelection)clearSelection();
        }else if(edit==PasteSelection){
            if(pixelClipboard.mask.bits.empty()){status="No pixels copied";return;}
            auto& m=pixelClipboard.mask;
            mask=pastePixels(c,pixelClipboard,{edit,m.w,m.h,0,0},false);
            if(mask.empty())mask={};
        }else if(edit==DeleteSelection){
            erasePixels(c,mask);clearSelection();
        }else{
            auto clip=copyPixels(c,mask);
            erasePixels(c,mask);
            mask=pastePixels(c,clip,{edit,mask.w,mask.h,dx,dy},false);
            if(mask.empty())mask={};
        }
        history.commit(c);mark();
    }
    void selectionAction(int id){
        menu=0;selecting=true;dragSelection=false;
        if(id<=123){
            clearSelection();selectionShape=SelectShape(id-121);
            status="Drag to select";return;
        }
        if(id==124){insideSelection=!insideSelection;status=insideSelection?"Inside selection":"Touch selection";return;}
        if(id==125){
            dragSelection=hasSelection();
            status=dragSelection?"Drag to move selection":"Select an area first";return;
        }
        if(id>=126&&id<=130){applySelection(Edit(id-125));return;}
        if(id==131||id==132){
            if(!hasSelection()){status="Select an area first";return;}
            if(auto& strokes=c.current().strokes;strokes){
                strokeClipboard.clear();
                for(auto i:selected)strokeClipboard.push_back((*strokes)[i]);
            }else pixelClipboard=copyPixels(c,mask);
            if(id==132)applySelection(DeleteSelection);
            else status="Selection copied";
            return;
        }
        if(id==133)applySelection(PasteSelection);
        if(id==134)applySelection(DeleteSelection);
        if(id==135){clearSelection();status="Selection cleared";}
        if(id==136){
            if(!hasSelection()||!c.current().strokes){status="Select strokes first";return;}
            if(c.current().locked||!c.current().visible||!c.current().opacity){
                status="Check active layer";return;
            }
            auto next=make_shared<Strokes>(*c.current().strokes);
            for(auto i:selected){
                auto stroke=make_shared<Stroke>(*(*next)[i]);
                stroke->ink=brush.ink;stroke->radius=brush.radius;
                stroke->alpha=brush.alpha;stroke->tip=brush.tip;
                (*next)[i]=move(stroke);
            }
            if(replaceStrokes(c,history,move(next)))mark();
            else status="Stroke layer limit";
        }
    }
    void brushPanel(){
        label({270,136,540,48},"Brush tip",fg);
        const char* names[]={"Round","Soft","Pencil","Marker"};
        for(int i=0;i<4;i++)btn(272+164*i,215,155,names[i],140+i,brush.tip==i);
        label({270,300,656,44},"Adjust radius and opacity in the palette",fg);
    }
    bool finishStroke(){
        auto scene=c.current().strokes;
        if(!scene)return false;
        if(geometric())path=brush.outline(anchor,last,clamp(brush.radius,2,12));
        if(path.empty())return true;
        auto stroke=make_shared<Stroke>();
        stroke->ink=brush.ink;stroke->radius=brush.radius;
        stroke->alpha=brush.alpha;stroke->tip=brush.tip;stroke->points=move(path);
        auto next=make_shared<Strokes>(*scene);
        next->push_back(stroke);
        if(pathLimit||!validScene(*next)){
            c.cancel();status="Stroke layer limit";return true;
        }
        if(geometric())drawStroke(c,*stroke);
        c.current().strokes=move(next);
        history.commit(c,move(scene));rememberInk();mark();
        return true;
    }
    bool pathLimit=false;
    void layerMenu(){
        label({270,135,550,46},"Layers   "+to_string(c.layers.size())+" / "+to_string(c.limit()),fg);
        for(int i=0;i<int(c.layers.size());i++){
            auto& l=c.layers[i];
            int y=190+(int(c.layers.size())-1-i)*49;
            btn(267,y,196,(l.strokes?"S  ":"")+l.name,200+i,i==c.active,44);
            btn(469,y,68,l.visible?"On":"Off",210+i,l.visible,44);
            btn(543,y,84,l.locked?"Locked":"Free",220+i,l.locked,44);
        }
        btn(646,190,136,"+ Layer",230,false,46);btn(790,190,140,"Duplicate",231,false,46);
        btn(646,243,136,"Up",232,false,46);btn(790,243,140,"Down",233,false,46);
        btn(646,296,136,"Rename",234,false,46);btn(790,296,140,"Delete",235,false,46);
        btn(646,349,284,"Merge down",236,false,46);
        label({647,406,282,43},"Opacity "+to_string((c.current().opacity*100+127)/255)+"%",fg);
        btn(646,453,136,"- 5%",237,false,46);btn(790,453,140,"+ 5%",238,false,46);
        btn(646,507,284,"+ Stroke layer",246);
    }
    void finishName(bool accept){
        SDL_StopTextInput();
        if(accept&&layerName.find_first_not_of(' ')!=string::npos){
            c.current().name=layerName.substr(layerName.find_first_not_of(' '));mark();
        }
        menu=5;refresh=true;
    }
    void layerAction(int id){
        if(id==199){menu=5;return;}
        clearSelection();
        if(id==240||id==241){finishName(id==240);return;}
        if(id==242){menu=5;return;}
        if(id==243||id==244){
            menu=5;
            if(!c.drop(id==244)){status="Check locks / order";return;}
            history=History();mark();return;
        }
        if(id<210){c.select(id-200);return;}
        if(id<220){auto& l=c.layers[id-210];l.visible=!l.visible;}
        else if(id<230){auto& l=c.layers[id-220];l.locked=!l.locked;}
        else if(id==230||id==231||id==246){
            if(!c.insert(id==231,id==246)){status="Layer limit reached";return;}
            for(auto stack:{&history.back,&history.forward})
                for(auto& change:*stack)if(change.layer>=c.active)++change.layer;
        }else if(id<=233){
            int to=c.active+(id==232?1:-1);
            if(to<0||to>=int(c.layers.size()))return;
            for(auto stack:{&history.back,&history.forward})for(auto& change:*stack){
                if(change.layer==to)change.layer=c.active;
                else if(change.layer==c.active)change.layer=to;
            }
            c.reorder(to);
        }else if(id==234){
            layerName=c.current().name;menu=6;SDL_StartTextInput();return;
        }else if(id<=236){
            if(c.current().locked||c.layers.size()==1||
                (id==236&&(!c.active||!c.current().visible||c.layers[c.active-1].locked||!c.layers[c.active-1].visible))){
                status="Check locks / order";return;
            }
            menu=7;pendingAction=id;return;
        }else{
            int percent=(c.current().opacity*100+127)/255;
            c.current().opacity=(clamp(percent+(id==237?-5:5),0,100)*255+50)/100;
        }
        c.invalidate();mark();
    }
    void render(){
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
        for(auto& b:buttons)drawButton(b);
        SDL_RenderPresent(ren);refresh=false;
    }
    void mark(){
        edited=autoPending=true;changed=SDL_GetTicks();status="Editing";
    }
    void autosave(){
        if(!autoPending||down)return;
        bool saved=saveFile(dir+"Paint-auto.paint",projectCode(c,brush));
        status=saved?"Autosaved":"Autosave failed";
        autoPending=false;refresh=true;
    }
    void action(int id,bool confirmed=false){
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
        if(saving){
            bool ok=false;
            if(id==34)ok=saveFile(path,projectCode(c,brush));
            else{
                auto flat=c.flatten(id==36);
                ok=id==36?bmp(path,flat,true):saveFile(path,id==35?png(flat):encode(flat));
            }
            if(ok&&id==34)edited=false;
            status=ok?"Saved slot "+to_string(slot):"Save failed";return;
        }
        if(copying){
            auto s=id==41?projectCode(c,brush):encode(c.flatten());
            if(s.size()>400000){status="Too long - use file";return;}
            status=!s.empty()&&SDL_SetClipboardText(s.c_str())==0?"Copied":"Copy failed";return;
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
        if(!ok)return;
        history=History();clearSelection();selecting=false;
        if(id==28||id==39||id==38)c=Canvas(move(im));else c=move(incoming);
        SDL_DestroyTexture(tex);tex=nullptr;
        action(16);edited=id!=37&&id!=28;autoPending=false;
        status=id==28?"New canvas":"Opened";
    }
    // Palette state is independent of the artwork and undo history.
    int palettePage=0;
    bool rgbMode=false;
    vector<Color> recent,favorites;
    float hue=0,sat=0,val=0;
    Color synced=0;
    SDL_Texture* gradient=nullptr;
    float cachedHue=-1;
    static constexpr int panelX=986,panelW=200,svY=136,svH=145;
    static Color hsv(float h,float s,float v){
        Color result=0xff000000u;
        for(int i=0;i<3;i++){
            float k=fmodf(5-2*i+h/60,6);
            float f=v*(1-s*clamp(min(k,4-k),0.f,1.f));
            result|=Color(lroundf(255*f))<<(16-8*i);
        }
        return result;
    }
    void syncInk(){
        if(synced==brush.ink)return;
        synced=brush.ink;
        float r=((synced>>16)&255)/255.f,g=((synced>>8)&255)/255.f,b=(synced&255)/255.f;
        val=max({r,g,b});
        float range=val-min({r,g,b});
        sat=val?range/val:0;
        if(range>0){
            hue=60*(val==r?(g-b)/range:val==g?2+(b-r)/range:4+(r-g)/range);
            if(hue<0)hue+=360;
        }
    }
    void selectInk(Color ink){
        brush.ink=ink;
        if(brush.tool==Erase)brush.tool=Pen;
        syncInk();
    }
    void rememberInk(){
        if(brush.tool==Erase)return;
        recent.erase(remove(recent.begin(),recent.end(),brush.ink),recent.end());
        recent.insert(recent.begin(),brush.ink);
        if(recent.size()>12)recent.pop_back();
    }
    void loadFavorites(){
        favorites.clear();
        ifstream f(dir+"Paint-colors.txt");
        Color c;
        while(favorites.size()<12&&f>>hex>>c){
            if(c<=0xffffff)favorites.push_back(c|0xff000000u);
        }
    }
    void toggleFavorite(){
        auto next=favorites;
        auto it=find(next.begin(),next.end(),brush.ink);
        if(it!=next.end())next.erase(it);
        else if(next.size()==12){status="Saved full - remove one";return;}
        else next.push_back(brush.ink);
        string data="\n";
        for(Color c:next){
            char buf[10];snprintf(buf,sizeof buf,"%06X\n",unsigned(c&0xffffff));data+=buf;
        }
        if(!saveFile(dir+"Paint-colors.txt",data)){status="Palette save failed";return;}
        favorites.swap(next);status="Palette saved";
    }
    void ring(int x,int y,int radius,Color col){
        color(col);
        int prev=radius;
        for(int j=0;j<=radius;j++){
            int end=int(round(sqrt(radius*radius-j*j)));
            for(int sign:{1,-1})for(int side:{1,-1})
                SDL_RenderDrawLine(ren,x+sign*end,y+side*j,x+sign*prev,y+side*j);
            prev=end;
        }
    }
    void drawGradient(){
        SDL_Rect areaSV{panelX,svY,panelW,svH};
        if(!gradient){
            gradient=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,panelW,svH);
            cachedHue=-1;
        }
        if(gradient&&cachedHue!=hue){
            vector<Color> pixels(panelW*svH);
            for(int x=0;x<panelW;x++){
                Color base=hsv(hue,float(x)/(panelW-1),1);
                for(int y=0;y<svH;y++){
                    Color out=0xff000000u;
                    for(int shift:{0,8,16})
                        out|=((((base>>shift)&255)*(svH-1-y)+(svH-1)/2)/(svH-1))<<shift;
                    pixels[y*panelW+x]=out;
                }
            }
            if(SDL_UpdateTexture(gradient,nullptr,pixels.data(),panelW*4)==0)cachedHue=hue;
        }
        if(gradient&&cachedHue==hue)SDL_RenderCopy(ren,gradient,nullptr,&areaSV);
        else for(int y=0;y<svH;y+=4)for(int x=0;x<panelW;x+=4)
            rect({panelX+x,svY+y,4,4},hsv(hue,x/199.f,1-y/144.f));
        int x=panelX+int(round(sat*199)),y=svY+int(round((1-val)*144));
        ring(x,y,8,black);ring(x,y,7,white);ring(x,y,6,white);
        for(int i=0;i<200;i++)rect({panelX+i,294,1,23},hsv(360.f*i/199,1,1));
        x=panelX+int(round(hue/360*199));
        for(int offset:{-4,4}){
            rect({x+offset-1,291,3,29},black);rect({x+offset,292,1,27},white);
        }
    }
    void track(int y,int value,int maximum,Color trackColor){
        rect({994,y-3,180,6},dark?0xff52627a:0xffccd5e4);
        int x=994+180*value/maximum;
        rect({994,y-3,x-994,6},trackColor);
        rect({x-6,y-11,12,22},trackColor);
    }
    void drawPalette(){
        syncInk();
        rect({986,77,43,46},brush.ink);
        char buf[12];snprintf(buf,sizeof buf,"#%06X",unsigned(brush.ink&0xffffff));
        label({1031,77,95,46},buf,fg);
        btn(1128,77,58,rgbMode?"HSV":"RGB",60,rgbMode,46);
        if(!rgbMode)drawGradient();
        else for(int i=0;i<3;i++){
            int y=132+i*65,n=(brush.ink>>(16-i*8))&255;
            btn(986,y,42,"-",70+i*2,false,34);
            btn(1144,y,42,"+",71+i*2,false,34);
            label({1029,y,114,34},string(1,"RGB"[i])+" "+to_string(n),fg);
            track(y+49,n,255,array<Color,3>{0xffd75769,0xff319768,0xff447fe4}[i]);
        }
        label({986,330,200,29},"Radius "+to_string(brush.radius),fg);
        track(374,brush.radius,32,accent);
        label({986,389,200,29},"Opacity "+to_string(int(round(brush.alpha*100./255)))+"%",fg);
        track(433,brush.alpha,255,accent);
        for(int i=0;i<3;i++)
            btn(986+68*i,456,64,array<string,3>{"Base","Recent","Saved"}[i],61+i,palettePage==i,41);
        static const vector<Color> base={black,white,0xffe36b76,0xfff39b54,0xffefcb51,0xff55af87,
            0xff59bad1,0xff346acf,0xff835dcc,0xffdf83b4,0xff91614c,0xff8993a3};
        auto& list=palettePage==0?base:palettePage==1?recent:favorites;
        for(int i=0;i<12;i++){
            SDL_Rect r{986+i%4*51,505+i/4*50,46,44};
            if(i<int(list.size()))buttons.push_back({r,"",100+i,list[i],fg});
            else rect(r,dark?0xff232d40:0xffdee5ef);
        }
        if(palettePage==2){
            bool saved=find(favorites.begin(),favorites.end(),brush.ink)!=favorites.end();
            btn(986,657,200,saved?"Remove color":"+ Save color",64,!saved,43);
        }else label({986,657,200,43},to_string(c.im.w)+" x "+to_string(c.im.h),fg);
    }
    void adjust(int x,int y){
        int n=clamp(x-994,0,180);
        if(slider==3)brush.radius=(n*32+90)/180;
        else if(slider==4)brush.alpha=max(1,(n*255+90)/180);
        else if(slider==5||slider==6){
            if(slider==5){sat=clamp((x-panelX)/199.f,0.f,1.f);val=1-clamp((y-svY)/144.f,0.f,1.f);}
            else hue=360*clamp((x-panelX)/199.f,0.f,1.f);
            synced=brush.ink=hsv(hue,sat,val);
            if(brush.tool==Erase)brush.tool=Pen;
        }else{
            int shift=16-slider*8;
            selectInk((brush.ink&~(255u<<shift))|(((n*255+90)/180)<<shift));
        }
    }
    void paletteAction(int id){
        if(id==60)rgbMode=!rgbMode;
        else if(id<64)palettePage=id-61;
        else if(id==64)toggleFavorite();
        else{
            int shift=16-8*((id-70)/2);
            int v=(brush.ink>>shift)&255;
            selectInk((brush.ink&~(255u<<shift))|(Color(clamp(v+(id%2?1:-1),0,255))<<shift));
        }
    }
    void drawButton(const Button& b){
        auto r=b.r;
        rect(r,b.bg);
        if(b.action>=100&&b.action<112){
            if(b.bg==brush.ink){
                for(int j=1;j<=4;j++){
                    SDL_Rect edge{r.x+j,r.y+j,r.w-j*2,r.h-j*2};
                    color(j<3?black:white);SDL_RenderDrawRect(ren,&edge);
                }
            }
            return;
        }
        if(b.action<0||b.action>7){label(r,b.title,b.fg);return;}
        int x=r.x+r.w/2-14,y=r.y+6;
        color(b.fg);
        auto path=[&](initializer_list<SDL_Point> points){
            for(int j=0;j<2;j++){
                vector<SDL_Point> line;
                for(auto p:points)line.push_back({p.x+x+j,p.y+y});
                SDL_RenderDrawLines(ren,line.data(),int(line.size()));
            }
        };
        switch(b.action){
            case Pen:path({{2,26},{4,18},{20,2},{26,8},{10,24},{2,26}});
                path({{16,6},{22,12}});path({{4,18},{10,24}});break;
            case Erase:path({{8,25},{1,18},{17,2},{26,11},{12,25},{26,25}});
                path({{8,11},{17,20}});break;
            case Fill:path({{1,15},{13,3},{25,15},{13,27},{1,15},{25,15}});
                path({{5,1},{14,10}});path({{24,19},{21,25},{27,25},{24,19}});break;
            case Pick:path({{2,26},{4,19},{20,3},{25,3},{25,8},{9,24},{2,26}});
                path({{12,7},{21,16}});break;
            case Line:path({{3,25},{25,3}});rect({x,y+22,6,6},b.fg);rect({x+22,y,6,6},b.fg);break;
            case Box:for(int i=0;i<2;i++){SDL_Rect a{x+1+i,y+4+i,27-2*i,21-2*i};SDL_RenderDrawRect(ren,&a);}break;
            case Oval:ring(x+14,y+14,12,b.fg);ring(x+14,y+14,11,b.fg);break;
            case Pan:path({{14,1},{14,27}});path({{1,14},{27,14}});
                path({{9,6},{14,1},{19,6}});path({{9,22},{14,27},{19,22}});
                path({{6,9},{1,14},{6,19}});path({{22,9},{27,14},{22,19}});break;
        }
        label({r.x,r.y+36,r.w,29},b.title,b.fg);
    }
    void press(int x,int y){
        refresh=true;
        SDL_Point pt{x,y};
        for(auto& b:buttons)if(SDL_PointInRect(&pt,&b.r)){
            if(b.action==245)layerName.clear();
            else if(b.action>=199)layerAction(b.action);
            else if(b.action==120)menu=8;
            else if(b.action>=121&&b.action<=136)selectionAction(b.action);
            else if(b.action==139)menu=9;
            else if(b.action>=140&&b.action<=143){
                brush.tip=BrushTip(b.action-140);
                brush.radius=array<int,4>{4,12,1,9}[brush.tip];
                brush.alpha=array<int,4>{255,190,160,105}[brush.tip];
                selectInk(brush.ink);brush.tool=Pen;
                menu=0;
            }
            else if(b.action==19&&menu==6)finishName(false);
            else if(b.action>=100)selectInk(b.bg);
            else if(b.action>=60)paletteAction(b.action);
            else action(b.action);
            return;
        }
        if(menu)return;
        if(x>=980&&y>=130&&y<452){
            if(y>=389)slider=4;
            else if(y>=328)slider=3;
            else if(rgbMode)slider=clamp((y-132)/65,0,2);
            else slider=y<287?5:6;
            adjust(x,y);return;
        }
        auto d=view();
        if(!SDL_PointInRect(&pt,&area)||!SDL_PointInRect(&pt,&d))return;
        last=anchor=pixel(x,y);mouse={x,y};
        if(selecting){down=true;path={last};return;}
        if(brush.tool==Pick){brush.ink=over(white,c.composite(last.y*c.im.w+last.x));brush.tool=Pen;return;}
        if(brush.tool!=Pan&&(c.current().locked||!c.current().visible||!c.current().opacity)){
            status="Check active layer";return;
        }
        if(c.current().strokes&&(brush.tool==Fill||brush.tool==Erase)){
            status="Use a pixel layer for fill or eraser";return;
        }
        if(brush.tool==Fill){brush.flood(c,last);rememberInk();history.commit(c);mark();return;}
        down=true;pathLimit=false;path.clear();
        if(c.current().strokes&&brush.tool==Pen)path.push_back(last);
        if(brush.tool==Pen||brush.tool==Erase)brush.stamp(c,last.x,last.y);
    }
    void motion(int x,int y){
        if(slider>=0){adjust(x,y);refresh=true;return;}
        if(!down)return;
        refresh=true;
        Point p=pixel(x,y);
        if(selecting){
            if(selectionShape==SelectLasso&&!dragSelection&&(p.x!=last.x||p.y!=last.y)){
                if(path.size()<2048)path.push_back(p);else path.back()=p;
            }
            last=p;return;
        }
        if(brush.tool==Pan){dx+=x-mouse.x;dy+=y-mouse.y;mouse={x,y};}
        else if((brush.tool==Pen||brush.tool==Erase)&&(p.x!=last.x||p.y!=last.y)){
            if(c.current().strokes){
                if(path.size()==maxStrokePoints)pathLimit=true;
                if(!pathLimit)path.push_back(p);
            }
            if(!pathLimit)brush.line(c,last,p);
        }
        last=p;
    }
    void release(){
        slider=-1;
        if(down&&selecting){
            if(dragSelection){
                if(last.x!=anchor.x||last.y!=anchor.y)applySelection(MoveSelection,last.x-anchor.x,last.y-anchor.y);
                dragSelection=false;
            }else selectRegion();
        }else if(down&&brush.tool!=Pan&&!finishStroke()){
            if(geometric())brush.shape(c,anchor,last);
            rememberInk();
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
                        if(!menu&&!selecting&&inArea(touchStart)&&(brush.tool==Fill||brush.tool==Pick))return;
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
        SDL_DestroyTexture(gradient);
        SDL_DestroyTexture(tex);
    }
};
}
