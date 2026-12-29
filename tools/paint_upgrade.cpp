// Standalone console entry point. On a tablet put it beside hp1..hp8.
#define SDL_MAIN_HANDLED
#if __has_include("hp8.hpp")
#include "hp8.hpp"
#else
#include "../src/hp8.hpp"
#endif
#include <iostream>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
using namespace paint;
static bool upgrade(const string& file){
    auto input=readProject(file);
    Brush b;Canvas c(Image(1,1));
    if(input.compare(0,4,"PT1:")&&input.compare(0,4,"PT2:")){
        cerr<<"Unknown or unreadable: "<<file<<"\n";return false;
    }
    if(!loadProject(input,c,b)){cerr<<"Invalid: "<<file<<"\n";return false;}
    if(input.compare(0,4,"PT2:")==0){cout<<"Already PT2: "<<file<<"\n";return true;}
    auto data=projectCode(c,b);
    Brush check;Canvas test(Image(1,1));
    auto verify=[&](const string& bytes){
        return loadProject(bytes,test,check)&&test.layers.size()==1&&test.im.w==c.im.w&&
          test.im.h==c.im.h&&test.im.p==c.im.p&&check.ink==b.ink&&check.radius==b.radius&&check.alpha==b.alpha;
    };
    if(!verify(data)){cerr<<"Verification failed: "<<file<<"\n";return false;}
    string out=file.substr(0,file.size()-6)+".pt2.paint";
    int fd=open(out.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0){cerr<<"Skipped existing or unwritable: "<<out<<"\n";return false;}
    size_t pos=0;
    while(pos<data.size()){
        auto n=write(fd,data.data()+pos,data.size()-pos);
        if(n<=0)break;
        pos+=size_t(n);
    }
    if(close(fd)!=0||pos!=data.size()||!verify(readProject(out))){
        unlink(out.c_str());cerr<<"Write failed: "<<out<<"\n";return false;
    }
    cout<<"Verified: "<<out<<"\n";return true;
}
int main(int argc,char** argv){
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
