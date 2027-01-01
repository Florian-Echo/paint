#pragma once
#include "hp9.hpp"
#include "hp13.hpp"
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
// Keep the SDL_ttf implementation type opaque across header versions.
namespace paint {
struct Button {SDL_Rect r;string title;int action;Color bg,fg;};
struct App {
    SDL_Renderer* ren=nullptr;
    SDL_Texture* tex=nullptr;
#ifdef PAINT_TTF
    void* font=nullptr; // Accessed as TTF_Font* only inside hp7.cpp.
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
    int bootMs=-1; // first program frame, excludes Cxxdroid build time
    string dir,status="Ready";
    Color paper=white,fg=black,bg=0xffedf1f8,accent=0xff385bc9;
    void init(bool probe=true);
    void color(Color v);
    void rect(SDL_Rect r,Color v);
    void label(SDL_Rect r,string s,Color v);
    void btn(int x,int y,int w,string text,int id,bool active=false,int height=50);
    SDL_Rect view();
    Point pixel(int x,int y);
    bool geometric()const;
    bool inArea(Point p)const;
    void preview(SDL_Rect d);
    vector<Color> display;
    string layerName;
    bool selecting=false,dragSelection=false,insideSelection=false;
    SelectShape selectionShape=SelectBox;
    vector<Point> path;
    Mask mask;
    vector<size_t> selected;
    PixelClip pixelClipboard;
    Strokes strokeClipboard;
    void clearSelection();
    bool hasSelection()const;
    void selectionPanel();
    void selectRegion();
    void selectionPreview(SDL_Rect viewRect);
    void applySelection(Edit edit,int dx=0,int dy=0);
    void selectionAction(int id);
    void brushPanel();
    bool finishStroke();
    bool pathLimit=false;
    void layerMenu();
    void finishName(bool accept);
    void layerAction(int id);
    void render();
    void mark();
    void autosave();
    void action(int id,bool confirmed=false);
    // Palette state is independent of the artwork and undo history.
    int palettePage=0;
    bool rgbMode=false;
    vector<Color> recent,favorites;
    float hue=0,sat=0,val=0;
    Color synced=0;
    SDL_Texture* gradient=nullptr;
    float cachedHue=-1;
    static constexpr int panelX=986,panelW=200,svY=136,svH=145;
    static Color hsv(float h,float s,float v);
    void syncInk();
    void selectInk(Color ink);
    void rememberInk();
    void loadFavorites();
    void toggleFavorite();
    void ring(int x,int y,int radius,Color col);
    void drawGradient();
    void track(int y,int value,int maximum,Color trackColor);
    void drawPalette();
    void adjust(int x,int y);
    void paletteAction(int id);
    void drawButton(const Button& b);
    void press(int x,int y);
    void motion(int x,int y);
    void release();
    void cancelInput();
    void resetTouch();
    void pinch(Point a,Point b,Point A,Point B);
    void touch(const SDL_TouchFingerEvent& e);
    string lastCodec="Not loaded yet";
    TaskState task;
    bool asyncEnabled=false;
    // Preview is independent of the canvas, saving, and the background worker.
    bool animationPreview=false,forceLoaderFallback=false;
    int previewVariant=0;
    Uint32 previewStarted=0;
    string loaderBackend;
    void renderAnimationPreview();
    bool busy()const{return task.active;}
    bool beginTask(int id,const string& path);
    void finishTask(bool wait=false);
    void renderLoading();
    void close();
};
}
