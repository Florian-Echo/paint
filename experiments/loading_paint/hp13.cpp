#include "hp13.hpp"
#include <exception>

namespace paint {
namespace {
// The path is injected by CMake for our own target only. No search of shared
// Download storage, no network, and no arbitrary filenames from the document.
struct CodecScope {
    void* handle=nullptr;
    bool loaded=false;
    string note="Module disabled at build time";
    void open(){
#ifdef PAINT_CODEC_PATH
        handle=SDL_LoadObject(PAINT_CODEC_PATH);
        note=handle?"Module ABI or CRC self-check failed":SDL_GetError();
        if(handle){
            using Version=unsigned(*)();
            auto version=reinterpret_cast<Version>(SDL_LoadFunction(handle,"paint_codec_abi"));
            auto candidate=reinterpret_cast<CodecCrcFn>(SDL_LoadFunction(handle,"paint_codec_crc32"));
            const unsigned char check[]="123456789";
            if(version&&candidate&&version()==1&&candidate(check,9)==0xcbf43926u){
                codecCrc=candidate;
                loaded=true;note="ABI 1 and CRC self-check passed";
            }
        }
#endif
    }
    ~CodecScope(){
        codecCrc=nullptr; // No pointer survives module close.
        if(handle)SDL_UnloadObject(handle);
    }
};
}

bool backgroundAction(int id){
    return id==33||id==34||id==35||id==37||id==38||id==40||id==41||id==42||id==43||id==44;
}

TaskResult executeTask(int id,const string& path,const string& input,const Canvas& canvas,Brush brush,int slot){
    TaskResult result;
    result.brush=brush;
    try {
        CodecScope codec;codec.open();
        result.module=codec.loaded;result.moduleNote=codec.note;
        if(id==34||id==35||id==43){
            string data;
            if(id==34)data=projectCode(canvas,brush);
            else if(id==35)data=png(canvas.flatten());
            else data=encode(canvas.flatten());
            result.ok=saveFile(path,data);
            result.message=result.ok?"Saved slot "+to_string(slot):"Save failed";
        }else if(id==40||id==41){
            result.clipboard=id==41?projectCode(canvas,brush):encode(canvas.flatten());
            result.ok=!result.clipboard.empty()&&result.clipboard.size()<=400000;
            if(!result.ok){
                result.message=result.clipboard.size()>400000?"Too long - use file":"Copy failed";
                result.clipboard.clear();
            }
        }else{
            result.message="Cannot open / invalid";
            auto incoming=make_unique<Canvas>(Image(1,1));
            if(id==38){
                Image image(1,1);
                result.ok=unpng(readFile(path),image);
                if(result.ok)*incoming=Canvas(move(image));
            }else{
                const auto bytes=id==42?input:readProject(path);
                if(bytes.compare(0,4,"PT1:")==0||bytes.compare(0,4,"PT2:")==0)
                    result.message="Run paint_upgrade first";
                else result.ok=loadProject(bytes,*incoming,result.brush);
            }
            if(result.ok){
                result.incoming=move(incoming);
                result.message="Opened";
            }
        }
        if(!result.ok&&compressionState()==2&&
            (result.message=="Save failed"||result.message=="Copy failed"||result.message=="Cannot open / invalid"))
            result.message="No zlib - use BMP";
    }catch(const std::bad_alloc&){
        result.ok=false;result.incoming.reset();result.clipboard.clear();
        result.message="Not enough memory";
    }catch(...){
        result.ok=false;result.incoming.reset();result.clipboard.clear();
        result.message="Background task failed";
    }
    return result;
}
}
