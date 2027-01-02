#include "hp7.hpp"
#ifdef PAINT_TEST_CENTER
#include "test_center_ui.hpp"
#endif

namespace paint {

void App::press(int x,int y){
        if(busy())return;
        refresh=true;
        SDL_Point pt{x,y};
        if(animationPreview){
            // Only the explicit preview controls are interactive.
            for(const auto& b:buttons)if(SDL_PointInRect(&pt,&b.r)){int id=b.action;action(id);return;}
            return;
        }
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
#ifdef PAINT_TEST_CENTER
            else if(menu==10&&b.action>=60&&b.action<=99)tc::panelAction(*this,b.action);
#endif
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

void App::motion(int x,int y){
        if(busy()||animationPreview)return;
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

void App::release(){
        if(busy()||animationPreview)return;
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

void App::cancelInput(){
        if(busy())return;
        if(!c.pending.empty())c.cancel();
        down=false;slider=-1;touchStarted=false;refresh=true;
    }

void App::resetTouch(){
        if(busy())return;
        cancelInput();fingers.clear();pinching=false;ignoreTouch=false;
    }

void App::pinch(Point a,Point b,Point A,Point B){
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

void App::touch(const SDL_TouchFingerEvent& e){
        if(busy())return;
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
                pinching=fingers.size()==2&&!menu&&!animationPreview&&inArea(fingers[0].p)&&inArea(fingers[1].p);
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

}
