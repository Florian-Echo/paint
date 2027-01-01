#include "hp7.hpp"

namespace paint {

void App::clearSelection(){
        mask={};selected.clear();path.clear();dragSelection=false;
    }

bool App::hasSelection()const{
        return c.layers[c.active].strokes?!selected.empty():!mask.bits.empty();
    }

void App::selectionPanel(){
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

void App::selectRegion(){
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

void App::selectionPreview(SDL_Rect viewRect){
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

void App::applySelection(Edit edit,int dx,int dy){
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

void App::selectionAction(int id){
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

bool App::finishStroke(){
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

void App::layerMenu(){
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

void App::finishName(bool accept){
        SDL_StopTextInput();
        if(accept&&layerName.find_first_not_of(' ')!=string::npos){
            c.current().name=layerName.substr(layerName.find_first_not_of(' '));mark();
        }
        menu=5;refresh=true;
    }

void App::layerAction(int id){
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

}
