#include "hp16.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace paint::loader {
namespace {
constexpr double pi=3.14159265358979323846;
double length(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
double wrap(double x){return x-std::floor(x);}
double smooth(double x){x=std::clamp(x,0.0,1.0);return x*x*(3-2*x);}
Vec lerp(Vec a,Vec b,double q){return {a.x+(b.x-a.x)*q,a.y+(b.y-a.y)*q};}
Path makePath(std::vector<Vec> points,bool closed){
    Path p;p.closed=closed;
    for(auto v:points)
        if(p.points.empty()||length(p.points.back(),v)>1e-7)p.points.push_back(v);
    if(closed&&length(p.points.front(),p.points.back())>1e-7)p.points.push_back(p.points.front());
    p.length.assign(p.points.size(),0);
    for(size_t i=1;i<p.points.size();++i)
        p.length[i]=p.length[i-1]+length(p.points[i-1],p.points[i]);
    p.total=p.length.back();
    if(closed){
        const auto n=p.points.size()-1;
        for(size_t i=0;i<n;++i){
            Vec a=p.points[(i+n-1)%n],b=p.points[i],c=p.points[(i+1)%n];
            double ux=b.x-a.x,uy=b.y-a.y,vx=c.x-b.x,vy=c.y-b.y;
            double dot=(ux*vx+uy*vy)/(std::hypot(ux,uy)*std::hypot(vx,vy));
            if(dot<std::cos(25*pi/180))p.corners.push_back(p.length[i]/p.total);
        }
    }
    return p;
}
Design makeDesign(){
    constexpr double R=5.28;
    Vec c{10.77,6.074},d=rotate(c,1);
    Vec delta{d.x-c.x,d.y-c.y};
    double len=std::hypot(delta.x,delta.y),h=std::sqrt(R*R-len*len/4);
    Vec j{(c.x+d.x)/2+delta.y*h/len,(c.y+d.y)/2-delta.x*h/len};
    double end=std::atan2(j.y-c.y,j.x-c.x)+2*pi,begin=std::atan2(j.y-d.y,j.x-d.x);
    std::vector<Vec> arc;
    for(int i=0;i<=220;++i){
        double a=pi+(end-pi)*i/220;
        arc.push_back({c.x+R*std::cos(a),c.y+R*std::sin(a)});
    }
    arc.back()=j; // common intersection: exactly the same coordinate on both arcs
    std::vector<Vec> draw{{12,15.9},{5.49,12.14},{5.49,6.074}};
    draw.insert(draw.end(),arc.begin(),arc.end());
    std::vector<Vec> loop{{8.625,13.95},{5.49,12.14},{5.49,6.074}};
    loop.insert(loop.end(),arc.begin(),arc.end());
    // The first point of the second arc is already the intersection J.
    for(int i=1;i<=45;++i){
        double a=begin+(-2*pi/3-begin)*i/45;
        loop.push_back({d.x+R*std::cos(a),d.y+R*std::sin(a)});
    }
    loop.push_back({8.625,6.432});loop.push_back({8.625,13.95});
    Design out;
    out.draw=makePath(std::move(draw),false);out.loop=makePath(std::move(loop),true);
    for(size_t i=0;i<out.loop.points.size();++i)
        if(length(out.loop.points[i],j)<1e-6){out.junction=out.loop.length[i]/out.loop.total;break;}
    constexpr int samples=1024;
    out.clock.resize(samples+1,0);
    for(int i=1;i<=samples;++i){
        double dist=out.loop.cornerDistance((i-.5)/samples);
        double w=1+.22*(1-smooth(dist/.052));out.clock[i]=out.clock[i-1]+w;
    }
    double sum=out.clock.back();
    for(auto& v:out.clock)v/=sum;
    double z=out.junction*samples;
    auto lo=std::min(samples-1,int(z));
    out.junctionTime=out.clock[lo]+(out.clock[lo+1]-out.clock[lo])*(z-lo);
    return out;
}
}
Vec rotate(Vec p,int index){
    double a=index*pi/3,x=p.x-12,y=p.y-12;
    return {12+x*std::cos(a)-y*std::sin(a),12+x*std::sin(a)+y*std::cos(a)};
}
Vec Path::at(double f) const {
    if(points.empty()||total==0)return {};
    f=closed?wrap(f):std::clamp(f,0.0,1.0);
    double target=f*total;
    auto it=std::upper_bound(length.begin(),length.end(),target);
    if(it==length.end())return points.back();
    size_t i=size_t(it-length.begin());
    if(i==0)return points.front();
    return lerp(points[i-1],points[i],(target-length[i-1])/(length[i]-length[i-1]));
}
double Path::cornerDistance(double f) const {
    f=wrap(f);double dist=1;
    for(double c:corners){double d=std::abs(f-c);dist=std::min(dist,std::min(d,1-d));}
    return dist;
}
std::vector<Vec> Path::slice(double from,double to) const {
    if(!closed){from=std::clamp(from,0.0,1.0);to=std::clamp(to,0.0,1.0);}
    if(to<=from)return {at(from)};
    int n=std::max(1,int(std::ceil((to-from)*total/.16)));
    std::vector<Vec> result;result.reserve(n+1);
    for(int i=0;i<=n;++i)result.push_back(at(from+(to-from)*i/n));
    return result;
}
double Design::arcAtTime(double f) const {
    f=wrap(f);
    auto it=std::upper_bound(clock.begin(),clock.end(),f);
    if(it==clock.end())return 0;
    size_t i=size_t(it-clock.begin());
    if(i==0)return 0;
    return (i-1+(f-clock[i-1])/(clock[i]-clock[i-1]))/(clock.size()-1);
}
const Design& design(){static const Design d=makeDesign();return d;}
Frame frame(double milliseconds,int variant){
    Frame f;
    double t=std::max(0.0,milliseconds)/1000;
    f.drawProgress=smooth(t/1.85);
    if(t<1.85)return f;
    const double after=t-1.85;
    if(variant==0){
        // Start at the draw-end scale/brightness, then breathe without a jump.
        double phase=2*pi*after/3.2;
        f.scale=1+.025*std::sin(phase)*smooth(after/.45);
        f.base=.65+.105*std::sin(phase)*smooth(after/.45);
    }else{
        // Integrate a smoothstep 0.7-second acceleration, keeping one shared clock.
        double u=std::clamp(after/.7,0.0,1.0);
        double integrated=.7*(u*u*u-.5*u*u*u*u)+std::max(0.0,after-.7);
        const auto& d=design();
        f.head=d.arcAtTime(d.junctionTime+.315*integrated);
        f.effect=smooth(after/.85);
        f.tail=.185*(.58+.42*smooth(d.loop.cornerDistance(f.head)/.052));
    }
    return f;
}
}
