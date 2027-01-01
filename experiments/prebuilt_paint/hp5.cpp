#include "hp5.hpp"
#include <atomic>
#ifdef PAINT_CONSOLE_ONLY
#include <dlfcn.h>
#else
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#endif

namespace paint {

Zlib::Zlib(){
#ifdef PAINT_CONSOLE_ONLY
        for(auto name:{"libz.so","libz.so.1"})
            if((lib=dlopen(name,RTLD_NOW|RTLD_LOCAL)))break;
        if(lib){
            pack=reinterpret_cast<Fn>(dlsym(lib,"compress"));
            unpack=reinterpret_cast<Fn>(dlsym(lib,"uncompress"));
        }
#else
        for(auto name:{"libz.so","libz.so.1","zlib1.dll"})
            if((lib=SDL_LoadObject(name)))break;
        if(lib){
            pack=(Fn)SDL_LoadFunction(lib,"compress");
            unpack=(Fn)SDL_LoadFunction(lib,"uncompress");
        }
#endif
    }


namespace {
std::atomic<int> compressionStatus{0};
}
Zlib& zlibApi(){
    static Zlib api;
    static const bool recorded=[](){
        const bool ok=api.pack&&api.unpack;
        compressionStatus.store(ok?1:2,std::memory_order_release);
#ifndef PAINT_CONSOLE_ONLY
        SDL_Log("PAINT_ZLIB %s",ok?"LOADED_ON_DEMAND":"UNAVAILABLE - use BMP");
#endif
        return true;
    }();
    (void)recorded;
    return api;
}
int compressionState(){return compressionStatus.load(std::memory_order_acquire);}
thread_local CodecCrcFn codecCrc=nullptr;

unsigned crc(const string& s,size_t start,size_t n){
    if(codecCrc&&start<=s.size()&&n<=s.size()-start)
        return codecCrc(reinterpret_cast<const unsigned char*>(s.data()+start),n);
    static const auto table=[](){
        array<unsigned,256> a{};
        for(unsigned i=0;i<256;i++){
            unsigned v=i;
            for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);
            a[i]=v;
        }
        return a;
    }();
    unsigned v=~0u;
    for(size_t i=start;i<start+n;i++)v=table[(v^s[i])&255]^(v>>8);
    return ~v;
}

void append32(string& s,unsigned x){
    for(int i:{24,16,8,0})s+=char(x>>i);
}

unsigned read32(const string& s,size_t i){
    unsigned n=0;
    for(int j=0;j<4;j++)n=n*256+(unsigned char)s[i+j];
    return n;
}

void chunk(string& s,const string& name,const string& data){
    append32(s,data.size());
    auto pos=s.size();
    s+=name;s+=data;
    append32(s,crc(s,pos,s.size()-pos));
}

string png(const Image& im){
    auto& api=zlibApi();
    if(!api.pack)return {};
    bool rgba=any_of(im.p.begin(),im.p.end(),[](Color c){return (c>>24)!=255;});
    string raw;raw.reserve(im.h*((rgba?4:3)*im.w+1));
    for(int y=0;y<im.h;y++){
        raw+=char(0);
        for(int x=0;x<im.w;x++){
            auto v=im.p[y*im.w+x];
            for(int k:{16,8,0})raw+=char(v>>k);
            if(rgba)raw+=char(v>>24);
        }
    }
    unsigned long len=raw.size()+raw.size()/100+128;
    string zip(len,0);
    if(api.pack((unsigned char*)zip.data(),&len,(const unsigned char*)raw.data(),raw.size()))return {};
    zip.resize(len);
    string out="\x89PNG\r\n\x1a\n",header;
    append32(header,im.w);append32(header,im.h);
    header+=char(8);header+=char(rgba?6:2);header.append(3,0);
    chunk(out,"IHDR",header);chunk(out,"IDAT",zip);chunk(out,"IEND","");
    return out;
}

bool unpng(const string& in,Image& out){
    if(in.size()<57||in.compare(0,8,"\x89PNG\r\n\x1a\n"))return false;
    auto& api=zlibApi();
    if(!api.unpack)return false;
    int w=0,h=0,bpp=0;
    string data;
    bool end=false;
    for(size_t i=8;i+12<=in.size();){
        unsigned n=read32(in,i);
        if(n>in.size()-i-12||crc(in,i+4,n+4)!=read32(in,i+8+n))return false;
        string tag=in.substr(i+4,4);
        if(tag=="IHDR"){
            if(i!=8||n!=13)return false;
            w=read32(in,i+8);h=read32(in,i+12);
            if(!valid(w,h)||in[i+16]!=8||in[i+18]||in[i+19]||in[i+20])return false;
            int mode=in[i+17];
            if(mode!=2&&mode!=6)return false;
            bpp=mode==2?3:4;
        }else if(!bpp)return false;
        else if(tag=="IDAT")data.append(in,i+8,n);
        else if(tag=="IEND"){end=n==0&&i+12==in.size();break;}
        i+=12+n;
    }
    if(!end||data.empty())return false;
    int stride=w*bpp+1;
    unsigned long len=stride*h;
    vector<unsigned char> raw(len);
    if(api.unpack(raw.data(),&len,(const unsigned char*)data.data(),data.size())||len!=raw.size())return false;
    Image im(w,h);
    for(int y=0;y<h;y++){
        auto p=raw.data()+stride*y+1;
        int f=p[-1];if(f>4)return false;
        for(int i=0;i<w*bpp;i++){
            int a=i>=bpp?p[i-bpp]:0,b=y?p[i-stride]:0,c=y&&i>=bpp?p[i-stride-bpp]:0;
            int u=abs(b-c),v=abs(a-c),s=abs(a+b-2*c);
            int paeth=u<=v&&u<=s?a:v<=s?b:c;
            p[i]+=f==0?0:f==1?a:f==2?b:f==3?(a+b)/2:paeth;
        }
        for(int x=0;x<w;x++,p+=bpp){
            int alpha=bpp==4?p[3]:255;
            Color color=Color(alpha)<<24;
            for(int k=0;k<3;k++)color|=Color(p[k])<<(16-8*k);
            im.at(x,y)=color;
        }
    }
    out=move(im);return true;
}

string encode(const Image& im,const Brush* brush){
    auto bytes=png(im);if(bytes.empty())return {};
    string s=brush?"PT1:":"IM1:";
    if(brush){
        append32(s,brush->ink);s+=char(brush->radius);s+=char(brush->alpha);
    }
    s+=bytes;
    append32(s,crc(s,0,s.size()));
    string code=s.substr(0,4);
    code.reserve(8+s.size()*4/3);
    unsigned value=0;int bits=0;
    for(size_t i=4;i<s.size();i++){
        value=(value<<8)|(unsigned char)s[i];bits+=8;
        while(bits>=6){bits-=6;code+=alphabet[(value>>bits)&63];}
    }
    if(bits)code+=alphabet[(value<<(6-bits))&63];
    return code; // unpadded Base64
}

bool decode(const string& code,Image& out,Brush& brush){
    if(code.size()>21*1024*1024)return false;
    string s=code.substr(0,4);
    bool project=s=="PT1:";
    if(!project&&s!="IM1:")return false;
    unsigned value=0;int bits=0;
    for(size_t i=4;i<code.size();i++){
        char ch=code[i];if(ch==' '||ch=='\n'||ch=='\r'||ch=='\t')continue;
        auto k=alphabet.find(ch);if(k==string::npos)return false;
        value=value*64+k;bits+=6;
        if(bits>=8){bits-=8;s+=char(value>>bits);}
    }
    if(bits==6||(value&((1u<<bits)-1))||s.size()<24)return false;
    size_t n=s.size()-4;
    if(crc(s,0,n)!=read32(s,n))return false;
    Brush next=brush;
    if(project){
        next.ink=read32(s,4);next.radius=(unsigned char)s[8];next.alpha=(unsigned char)s[9];
        if(next.radius>32||next.alpha<1)return false;
    }
    int start=project?10:4;
    if(!unpng(s.substr(start,n-start),out))return false;
    brush=next;return true;
}

}
