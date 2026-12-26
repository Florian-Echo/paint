#include "../src/hp6.hpp"
#include <cassert>
#include <iostream>
using namespace paint;
int main(){
    Canvas c(Image(65,37));Brush b;History h;
    b.alpha=120;b.line(c,{0,0},{64,0});
    assert(c.im.at(0,0)==c.im.at(32,0)&&c.im.at(0,0)!=white);
    auto drawn=c.im.p;h.commit(c);h.step(c,false);assert(c.im.p==Image(65,37).p);
    h.step(c,true);assert(c.im.p==drawn);
    b.ink=0xff0022ff;b.flood(c,{64,36});assert(c.im.at(0,0)==drawn[0]);
    h.commit(c);h.step(c,false);assert(c.im.p==drawn);
    for(int mode=0;mode<2;mode++){
        Image im(1,1);Brush other;
        auto s=encode(c.im,mode?&b:nullptr);
        assert(decode(s,im,other)&&im.p==drawn);
        assert(!mode||other.ink==b.ink);
        s[10]^=1;assert(!decode(s,im,other)&&im.p==drawn);
    }
    assert(saveFile("sample.png",png(c.im)));
    Image tmp(1,1);
    assert(bmp("sample.bmp",c.im,true)&&bmp("sample.bmp",tmp,false)&&tmp.p==drawn);
    Canvas big(Image(2560,1440));b.flood(big,{0,0});
    assert(big.im.p.front()==big.im.p.back()&&big.im.p.back()!=white);
    auto s=encode(big.im,&b);assert(decode(s,tmp,b)&&tmp.p==big.im.p);
    cout<<"PASS, 2K flat project chars: "<<s.size()<<endl;
}
