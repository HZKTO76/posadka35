// №55. Проверка паузы, единственного выстрела и развилки у лестницы.
#include "../Source/Posadka35/PosadkaCourtesySound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaCourtesy;
using namespace PosadkaCourtesy::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;
constexpr const char* Names[]={"Idle","Entry","Blackout","Switch","Listen","Choose","Grip","Slip","Help","Leave","Review"};
constexpr int Seconds[]={0,6,4,0,4,0,0,2,8,8,0};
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

Pcm Check(Phase P)
{
    Take V;V.Cut(P);
    V.Pick=P==Phase::Leave ? 2:P==Phase::Help || P==Phase::Slip ? 1:0;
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
    std::printf("%s,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f\n",Names[int(P)],End,Peak,L,R,
        Both(DarkMs,SnapMs),Both(SnapMs,SnapMs+17),Both(FallMs,FallMs+25));
    assert(Peak>1800 && Peak<27000 && L>90. && R>90.);
    assert(Both(0,6)==0. && Both(End-6,End)==0.);
    if (P==Phase::Blackout)
    {
        assert(Both(DarkMs,SnapMs)<Both(34,206));
        assert(Both(SnapMs,SnapMs+17)>5.*Both(DarkMs,SnapMs));
        assert(Rms(Out,0,SnapMs,SnapMs+17)>Rms(Out,1,SnapMs,SnapMs+17));
        assert(Both(FallMs,FallMs+25)>2.*Both(FallMs+247,FallMs+288));
        Pcm Hit(Out.size());
        Detail::Report(Hit);
        const auto First=std::find_if(Hit.begin(),Hit.end(),[](auto X){return X!=0;});
        assert(First>=Hit.begin()+96*SnapMs && First<Hit.begin()+96*(SnapMs+1));
        assert(!Rms(Hit,0,FallMs+110,End) && !Rms(Hit,1,FallMs+110,End));
    }
    return Out;
}
}

int main()
{
    std::puts("phase,duration_ms,peak,rms_l,rms_r,rms_500_680,rms_680_697,rms_1230_1255");
    for (auto P:{Phase::Idle,Phase::Entry,Phase::Blackout,Phase::Switch,Phase::Listen,
                 Phase::Choose,Phase::Grip,Phase::Slip,Phase::Review}) Check(P);
    const auto Help=Check(Phase::Help),Leave=Check(Phase::Leave);
    assert(Help!=Leave);
    assert(Rms(Help,1,StandMs,StandMs+29)>Rms(Leave,1,StandMs,StandMs+29));
}
