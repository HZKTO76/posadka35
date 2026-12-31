// №54. Сверка шумов покоя, створок и отъезда с геометрией сцены.
#include "../Source/Posadka35/PosadkaBusStopSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaBusStop;
using namespace PosadkaBusStop::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;
constexpr const char* Names[]={"Idle","Entry","Observe","Check","Choose","Answer","Signal","Miss","Depart","Review"};
constexpr int Seconds[]={0,6,0,4,0,6,0,2,8,0};
static_assert(std::size(Names)==std::size(Seconds) && std::size(Names)==int(Phase::Review)+1);

double Rms(const Pcm& Out,int Ch,int From,int Until)
{
    double Sum=0.;
    for (int I=From*Ms;I<Until*Ms;++I)
    {
        const int X=Out.at(2*I+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(Ms*double(Until-From)));
}

Pcm Check(Take V,Phase P)
{
    V.Cut(P);
    const auto Out=Sound(V);
    const int End=Seconds[int(P)]*1000;
    assert(End==V.DurationMs() && Out.size()==size_t(96*End));
    assert(V.Audible()==!Out.empty());
    if (!End) return Out;
    V.T=.85;
    assert(Out==Sound(V));
    const auto Both=[&](int A,int B){return .5*(Rms(Out,0,A,B)+Rms(Out,1,A,B));};
    const double L=Rms(Out,0,0,End),R=Rms(Out,1,0,End);
    int Peak=0;
    for (const int X:Out) Peak=std::max(Peak,std::abs(X));
    std::printf("%s,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Names[int(P)],int(V.Call),
        int(V.Seal),int(V.Detour),V.Pick,End,Peak,L,R,Both(ShutMs,ShutMs+24),Both(End-500,End-200));
    assert(Peak>1800 && Peak<24000 && L>90. && R>90.);
    assert(Both(0,6)==0. && Both(End-6,End)==0.);
    if (P==Phase::Depart)
    {
        assert(BusTurn((ShutMs-60)*.001,Street::FrontLeaf).Z==90.);
        assert(BusTurn(ShutMs*.001,Street::BackLeaf).Z==90.);
        assert(!Travel(StartMs*.001) && Travel((StartMs+1)*.001)>0.);
        assert(Both(HissMs+25,HissMs+125)>2.*Both(75,HissMs));
        assert(Both(ShutMs,ShutMs+24)>2.*Both(ShutMs-30,ShutMs));
        // После трогания звук двигателя пересекает ось слушателя и уходит вправо.
        Pcm Diesel(Out.size());
        Detail::Diesel(Diesel,End,true);
        assert(Rms(Diesel,0,0,StartMs)>1.3*Rms(Diesel,1,0,StartMs));
        assert(Rms(Diesel,1,7300,7900)>1.3*Rms(Diesel,0,7300,7900));
        assert(Rms(Diesel,1,7300,7900)<.65*Rms(Diesel,1,5000,5400));
    }
    return Out;
}
}

int main()
{
    std::puts("phase,call,seal,detour,pick,duration_ms,peak,rms_l,rms_r,rms_shut,rms_tail");
    Take V;
    for (auto P:{Phase::Idle,Phase::Observe,Phase::Choose,Phase::Signal,Phase::Review}) Check(V,P);
    Check(V,Phase::Entry);
    const auto Plain=Check(V,Phase::Check);
    V.Seal=true;
    const auto Paper=Check(V,Phase::Check);
    V.Detour=V.Call=true;
    const auto Phone=Check(V,Phase::Check);
    assert(Paper!=Plain && Plain!=Phone && Phone!=Paper);
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        Check(V,Phase::Answer);
    }
    V.Call=false;
    Check(V,Phase::Answer);
    Check(V,Phase::Miss);
    const auto Photo=Check(V,Phase::Depart);
    V.Pick=1;
    const auto Wait=Check(V,Phase::Depart);
    constexpr int Begin=ShutterMs*Ms*2,End=(ShutterMs+130)*Ms*2;
    assert(std::equal(Wait.begin(),Wait.begin()+Begin,Photo.begin()));
    assert(!std::equal(Wait.begin()+Begin,Wait.begin()+End,Photo.begin()+Begin));
    assert(std::equal(Wait.begin()+End,Wait.end(),Photo.begin()+End));
}
