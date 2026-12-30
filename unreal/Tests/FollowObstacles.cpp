// From unreal/: c++ -std=c++20 -O2 Tests/FollowObstacles.cpp -o /tmp/follow && /tmp/follow
// Real follower and parked car layouts. Flat test floor, XY capsule sweeps and
// an approximate movement response in cm/s, not UE collision or path finding.
#include "../Source/Posadka35/PosadkaFollow.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
using PosadkaFollow::Point;
using PosadkaFollow::Stops;
using PosadkaFollow::Trail;
constexpr double Radius=33., Accel=1350., Brake=1150.;

double distance(Point a,Point b){ return std::hypot(a.X-b.X,a.Y-b.Y); }
double segmentDistance(Point a,Point b,Point p)
{
    const double dx=b.X-a.X,dy=b.Y-a.Y,length=dx*dx+dy*dy;
    const double t=length>0. ? std::clamp(((p.X-a.X)*dx+(p.Y-a.Y)*dy)/length,0.,1.) : 0.;
    return std::hypot(a.X+dx*t-p.X,a.Y+dy*t-p.Y);
}

struct Box
{
    double left,right,bottom,top;

    bool hits(Point a,Point b) const
    {
        // Rounded rectangle: two strips plus four disks at the corners.
        const auto strip=[&](double loX,double hiX,double loY,double hiY)
        {
            double enter=0.,leave=1.;
            const auto clip=[&](double p,double d,double lo,double hi)
            {
                if (!d) return p>=lo && p<=hi;
                double first=(lo-p)/d,last=(hi-p)/d;
                if (first>last) std::swap(first,last);
                enter=std::max(enter,first);
                leave=std::min(leave,last);
                return enter<=leave;
            };
            return clip(a.X,b.X-a.X,loX,hiX) && clip(a.Y,b.Y-a.Y,loY,hiY);
        };
        if (strip(left-Radius,right+Radius,bottom,top) || strip(left,right,bottom-Radius,top+Radius)) return true;
        for (double x:{left,right})
            for (double y:{bottom,top})
                if (segmentDistance(a,b,{x,y,89.})<=Radius) return true;
        return false;
    }
};

struct Body
{
    Point position;
    double vx=0.,vy=0.;

    double speed() const {return std::hypot(vx,vy);}
    Point step(Point d,double desired,double dt)
    {
        const double v=speed();
        if (desired>0.)
        {
            // Turn toward input with walking friction, then accelerate.
            const double turn=std::min(1.,8.*dt);
            vx+=(d.X*v-vx)*turn+Accel*d.X*dt;
            vy+=(d.Y*v-vy)*turn+Accel*d.Y*dt;
            const double limit=std::max(desired,v-Brake*dt);
            const double cap=std::max(1.,speed()/limit);
            vx/=cap;
            vy/=cap;
        }
        else if (v>0.)
        {
            const double k=std::max(0.,1.-(Brake/v+8.)*dt);
            vx*=k;
            vy*=k;
        }
        return {position.X+vx*dt,position.Y+vy*dt,position.Z};
    }
};

struct Stats
{
    int runs=0,contacts=0,arrivals=0,ready=0,maxProbes=0;
    double maxGap=0.;
};

void run(int model,int hz,int side,int sign,bool blocked,Stats& stats)
{
    const auto layout=PosadkaLineup::Layout(model);
    const double x=layout.Parked.X,y=layout.Parked.Y,dt=1./hz;
    const Box car{-x,x,-y,y};
    // A fence extends outwards from the bumper on the partner's side.
    const double edge=sign*(x+40.),outside=-side*650.;
    const Box fence{edge-8.,edge+8.,std::min(0.,outside),std::max(0.,outside)};
    Stops stops;
    stops.Available=true;
    for (int i=0;i<4;++i)
    {
        const int sx=i<2 ? 1 : -1,sy=i%2 ? 1 : -1;
        stops.Corners[i]={sx*(x+75.),sy*(y+75.),89.};
        stops.Doors[i]={sx*55.,sy*(y+70.),89.};
    }
    Body leader{{layout.Driver.X+38.,side*(y+66.),89.}};
    Body mate{{leader.position.X,-leader.position.Y,89.}};
    const auto fail=[&](const char* why)
    {
        std::fprintf(stderr,"%s: car=%d hz=%d side=%d sign=%d fence=%d lead=(%.1f,%.1f) mate=(%.1f,%.1f) speed=%.1f\n",
                     why,model,hz,side,sign,int(blocked),leader.position.X,leader.position.Y,
                     mate.position.X,mate.position.Y,mate.speed());
        std::abort();
    };
    const auto clear=[&](Point a,Point b){return !car.hits(a,b) && (!blocked || !fence.hits(a,b));};
    int probes=0;
    const auto walk=[&](Point from,Point& to)
    {
        if (++probes>12) fail("capsule sweep budget exceeded");
        if (!std::isfinite(to.X) || !std::isfinite(to.Y) || !std::isfinite(to.Z) ||
            std::abs(to.Z-89.)>36.) return false;
        to.Z=89.;
        return clear(from,to);
    };
    const auto door=[&](Point p,Point other)
    {
        const Point center{0.,0.,89.};
        return std::hypot(std::max(0.,std::abs(p.X)-x),std::max(0.,std::abs(p.Y)-y))<=130. &&
            segmentDistance(p,center,other)>2*Radius && (!blocked || !fence.hits(p,center));
    };
    const auto both=[&](){return door(leader.position,mate.position) && door(mate.position,leader.position);};
    if (!both() || !car.hits(leader.position,mate.position)) fail("invalid opposite doors");
    Trail trail;
    if (!trail.Following()) trail.Toggle();
    const auto tick=[&](int heading,int lateral,bool park)
    {
        const auto next=leader.step({double(heading),double(lateral),0.},(heading || lateral) ? 200. : 0.,dt);
        if (!clear(leader.position,next)) fail("invalid leader route");
        if (segmentDistance(leader.position,next,mate.position)<=2*Radius)
        {
            leader.vx=leader.vy=0.;
            ++stats.contacts;
        }
        else leader.position=next;
        probes=0;
        const auto order=trail.Step(dt,mate.position,leader.position,true,park,both(),stops,walk);
        stats.maxProbes=std::max(stats.maxProbes,probes);
        const double norm=std::hypot(order.Direction.X,order.Direction.Y);
        if (!(order.Speed>=0. && order.Speed<=550.) ||
            (order.Speed>0. && !(std::abs(norm-1.)<1.e-4))) fail("invalid movement order");
        const auto move=mate.step(order.Direction,order.Speed,dt);
        // Movement component would sweep the capsule even if the desired path
        // was clear. Reject an unsafe step, e.g. a sharp corner at speed.
        if (!clear(mate.position,move) || segmentDistance(mate.position,move,leader.position)<=2*Radius)
        {
            ++stats.contacts;
            mate.vx=mate.vy=0.;
        }
        else mate.position=move;
        if (!clear(mate.position,mate.position)) fail("inside solid");
    };
    for (int i=0;i<hz;++i) tick(0,0,false);
    for (int i=0;i<6*hz;++i) tick(sign,0,false);
    for (int i=0;i<5*hz;++i) tick(0,0,false);
    const double gap=distance(mate.position,leader.position);
    stats.maxGap=std::max(stats.maxGap,gap);
    if (gap>110. && gap<165. && mate.speed()<100./3.6) ++stats.arrivals;
    else fail("did not catch up and settle");
    // Walk back beside the other player, not directly through their capsule.
    for (int i=0;i<hz;++i) tick(0,side,false);
    for (int i=0;i<6*hz;++i) tick(-sign,0,false);
    for (int i=0;i<hz;++i) tick(0,-side,false);
    for (int i=0;i<6*hz;++i) tick(0,0,true);
    if (both() && mate.speed()<100./3.6) ++stats.ready;
    else fail("cannot board both");
    if (stats.contacts) fail("capsule contact");
    ++stats.runs;
}
}

int main()
{
    for (bool fence:{false,true})
    {
        Stats stats;
        for (int model=0;model<PosadkaLineup::Count;++model)
            for (int hz:{30,60,120})
                for (int side:{-1,1})
                    for (int sign:{-1,1}) run(model,hz,side,sign,fence,stats);
        std::printf("FollowObstacles fence=%d runs=%d arrived=%d ready=%d contacts=%d maxProbes=%d maxGap=%.1f cm\n",
                    int(fence),stats.runs,stats.arrivals,stats.ready,stats.contacts,stats.maxProbes,stats.maxGap);
    }
}
