#include "hp8.hpp"
#include "hp16.hpp"
#include <iostream>
#include <cstdlib>
#include <cmath>
void check(bool v,const char* label){if(!v){std::cerr<<"FAIL "<<label<<"\n";std::exit(1);}}
int main(){
    using namespace paint;
    check(compressionState()==0,"cold compression");
    auto a=loader::frame(2100,1);auto b=loader::frame(3500,1);
    (void)a;(void)b;
    check(loader::design().loop.total>0,"animation path");
    check(compressionState()==0,"animation does not load compression");
    Image src(7,5);src.at(2,3)=0x88331155;src.at(0,0)=0xff124567;
    Image out(1,1);Brush brush;
    auto p=png(src);check(!p.empty()&&compressionState()==1,"first PNG lazily loads zlib");
    check(unpng(p,out)&&out.p==src.p&&out.w==src.w&&out.h==src.h,"PNG pixels");
    auto im=encode(src);check(decode(im,out,brush)&&out.p==src.p,"IM1 pixels");
    Canvas before(src),after(Image(1,1));
    auto pt=projectCode(before,brush);
    check(!pt.empty()&&loadProject(pt,after,brush)&&after.flatten().p==before.flatten().p,"PT3 pixels");
    auto broken=pt;broken.back()=broken.back()=='0'?'1':'0';
    check(!loadProject(broken,after,brush),"PT3 checksum");
    std::cout<<"PAINT_PREBUILT_INTEGRATION PASS\n";
}
