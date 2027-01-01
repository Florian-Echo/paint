// Standalone console entry point. On a tablet put it beside hp1..hp8.
#define PAINT_CONSOLE_ONLY
#if __has_include("hp8.hpp")
#include "hp8.hpp"
#else
#include "../legacy/v0.5/hp8.hpp"
#endif
#include <iostream>
#include <cerrno>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
using namespace paint;
static bool upgrade(const string& file){
    auto input=readProject(file);
    Brush b;Canvas c(Image(1,1));
    string version=input.substr(0,4);
    bool loaded=false;
    if(version=="PT3:"){
        if(!loadProject(input,c,b)){cerr<<"Invalid PT3: "<<file<<"\n";return false;}
        cout<<"Already PT3: "<<file<<"\n";return true;
    }
    if(version=="PT2:")loaded=loadPlanes(input,c,b,false);
    else if(version=="PT1:"){
        Image image(1,1);
        loaded=decode(input,image,b);
        if(loaded)c=Canvas(move(image));
    }else{
        cerr<<"Unknown or unreadable: "<<file<<"\n";return false;
    }
    if(!loaded){cerr<<"Invalid "<<version<<" "<<file<<"\n";return false;}
    string().swap(input);
    auto data=projectCode(c,b);
    auto verify=[&](const string& bytes){
        Brush check;Canvas test(Image(1,1));
        if(!loadProject(bytes,test,check)||test.layers.size()!=c.layers.size()||
           test.im.w!=c.im.w||test.im.h!=c.im.h||test.active!=c.active||
           check.ink!=b.ink||check.radius!=b.radius||check.alpha!=b.alpha)return false;
        for(size_t i=0;i<c.layers.size();i++){
            auto& a=c.layers[i];auto& b=test.layers[i];
            if(a.name!=b.name||a.visible!=b.visible||a.locked!=b.locked||
               a.opacity!=b.opacity||b.strokes||c.pixels(i)!=test.pixels(i))return false;
        }
        return true;
    };
    if(!verify(data)){cerr<<"Verification failed: "<<file<<"\n";return false;}
    string out=file.substr(0,file.size()-6)+".pt3.paint";
    int fd=open(out.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0){
        if(errno==EEXIST&&verify(readProject(out))){
            cout<<"Verified existing: "<<out<<"\n";return true;
        }
        cerr<<"Existing or unwritable: "<<out<<"\n";return false;
    }
    size_t pos=0;
    while(pos<data.size()){
        auto n=write(fd,data.data()+pos,data.size()-pos);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        pos+=size_t(n);
    }
    if(close(fd)!=0||pos!=data.size()||!verify(readProject(out))){
        unlink(out.c_str());cerr<<"Write failed: "<<out<<"\n";return false;
    }
    cout<<"Verified: "<<out<<"\n";return true;
}
int main(int argc,char** argv){
    if(!zlibApi.pack||!zlibApi.unpack){
        cerr<<"Cannot load system zlib (libz.so). No files were changed.\n";
        return 1;
    }
    vector<string> args(argv+1,argv+argc);
    if(args.empty()){
        cout<<"Path to .paint file or directory: "<<flush;
        string path;getline(cin,path);args.push_back(path);
    }
    bool ok=true;
    for(auto path:args){
        struct stat st{};
        if(stat(path.c_str(),&st)){cerr<<"Cannot access "<<path<<"\n";ok=false;continue;}
        if(S_ISDIR(st.st_mode)){
            auto dir=opendir(path.c_str());
            if(!dir){ok=false;continue;}
            vector<string> files;
            while(auto e=readdir(dir)){
                string name=e->d_name;
                if(name.size()>6&&name.substr(name.size()-6)==".paint")files.push_back(path+"/"+name);
            }
            closedir(dir);
            for(auto& f:files)if(!upgrade(f))ok=false;
        }else if(path.size()<=6||path.substr(path.size()-6)!=".paint"||!upgrade(path))ok=false;
    }
    return ok?0:1;
}
