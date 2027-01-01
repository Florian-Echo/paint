#include "hp7.hpp"

namespace paint {

void App::brushPanel(){
        label({270,136,540,48},"Brush tip",fg);
        const char* names[]={"Round","Soft","Pencil","Marker"};
        for(int i=0;i<4;i++)btn(272+164*i,215,155,names[i],140+i,brush.tip==i);
        label({270,300,656,44},"Adjust radius and opacity in the palette",fg);
    }

Color App::hsv(float h,float s,float v){
        Color result=0xff000000u;
        for(int i=0;i<3;i++){
            float k=fmodf(5-2*i+h/60,6);
            float f=v*(1-s*clamp(min(k,4-k),0.f,1.f));
            result|=Color(lroundf(255*f))<<(16-8*i);
        }
        return result;
    }

void App::syncInk(){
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

void App::selectInk(Color ink){
        brush.ink=ink;
        if(brush.tool==Erase)brush.tool=Pen;
        syncInk();
    }

void App::rememberInk(){
        if(brush.tool==Erase)return;
        recent.erase(remove(recent.begin(),recent.end(),brush.ink),recent.end());
        recent.insert(recent.begin(),brush.ink);
        if(recent.size()>12)recent.pop_back();
    }

void App::loadFavorites(){
        favorites.clear();
        ifstream f(dir+"Paint-colors.txt");
        Color c;
        while(favorites.size()<12&&f>>hex>>c){
            if(c<=0xffffff)favorites.push_back(c|0xff000000u);
        }
    }

void App::toggleFavorite(){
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

void App::ring(int x,int y,int radius,Color col){
        color(col);
        int prev=radius;
        for(int j=0;j<=radius;j++){
            int end=int(round(sqrt(radius*radius-j*j)));
            for(int sign:{1,-1})for(int side:{1,-1})
                SDL_RenderDrawLine(ren,x+sign*end,y+side*j,x+sign*prev,y+side*j);
            prev=end;
        }
    }

void App::drawGradient(){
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

void App::track(int y,int value,int maximum,Color trackColor){
        rect({994,y-3,180,6},dark?0xff52627a:0xffccd5e4);
        int x=994+180*value/maximum;
        rect({994,y-3,x-994,6},trackColor);
        rect({x-6,y-11,12,22},trackColor);
    }

void App::drawPalette(){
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

void App::adjust(int x,int y){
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

void App::paletteAction(int id){
        if(id==60)rgbMode=!rgbMode;
        else if(id<64)palettePage=id-61;
        else if(id==64)toggleFavorite();
        else{
            int shift=16-8*((id-70)/2);
            int v=(brush.ink>>shift)&255;
            selectInk((brush.ink&~(255u<<shift))|(Color(clamp(v+(id%2?1:-1),0,255))<<shift));
        }
    }

void App::drawButton(const Button& b){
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

}
