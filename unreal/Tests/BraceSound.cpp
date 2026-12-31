// №56. Шумы роллеты в зависимости от решения Утюга.
#include "../Source/Posadka35/PosadkaBraceSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaBrace;
using namespace PosadkaBrace::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;
constexpr const char* Names[]={"Idle","Entry","Ready","Fall","Result","Lift","Choose","First","Next","Second","Exit","Review"};
constexpr int Seconds[]={0,6,0,4,4,0,0,4,0,4,4,0};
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

Pcm Check(Phase P,int Pick=0,bool Buddy=false,int Priority=0)
{
    Take V;V.Cut(P);
    V.Pick=Pick;V.Buddy=Buddy;V.Priority=Priority;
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
    std::printf("%s,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f\n",Names[int(P)],Pick,int(Buddy),Priority,End,Peak,L,R,
        Both(2400,2425),Both(2830,2855),Both(3150,3175));
    assert(Peak>1500 && Peak<27000 && L>90. && R>90.);
    assert(Both(0,6)==0. && Both(End-6,End)==0.);
    return Out;
}

void CheckRatchet()
{
    assert(Ratchet(-1).empty() && Ratchet(0).empty() && Ratchet(5).empty());
    std::array<Pcm,4> Tracks;
    for (int I=0;I<4;++I)
    {
        auto& Out=Tracks[I];
        Out=Ratchet(I+1);
        assert(Out==Ratchet(I+1));
        for (int J=0;J<I;++J) assert(Tracks[J]!=Out);
        const int End=int(Out.size()/96);
        assert(End>=150 && End<=300 && Out.size()==size_t(96*End));
        const double L=Rms(Out,0,0,End),R=Rms(Out,1,0,End);
        int Peak=0;
        for (int X:Out) Peak=std::max(Peak,std::abs(X));
        std::printf("Ratchet%d,,,,%d,%d,%.2f,%.2f,,,\n",I+1,End,Peak,L,R);
        assert(L>180. && R>L && Peak>3000 && Peak<27000);
        for (int Ch:{0,1})
        {
            assert(!Rms(Out,Ch,0,5) && !Rms(Out,Ch,End-6,End));
            assert(Rms(Out,Ch,7,52)>400.);
            if (I==3) assert(Rms(Out,Ch,100,150)>750.);
            else assert(Rms(Out,Ch,100,150)<125.);
        }
    }
}
}

int main()
{
    std::puts("phase,pick,buddy,priority,duration_ms,peak,rms_l,rms_r,rms_2400_2425,rms_2830_2855,rms_3150_3175");
    for (auto P:{Phase::Idle,Phase::Entry,Phase::Ready,Phase::Lift,Phase::Choose,
                 Phase::Next,Phase::Exit,Phase::Review}) Check(P);
    const auto Solo=Check(Phase::Fall,1),Assist=Check(Phase::Fall,2,true),Lost=Check(Phase::Fall,2,false);
    for (const auto* Alt:{&Assist,&Lost})
        assert(std::equal(Solo.begin(),Solo.begin()+2400*96,Alt->begin()));
    assert(Rms(Solo,1,2400,2425)>2*Rms(Assist,1,2400,2425));
    assert(Rms(Assist,1,2830,2855)>2*Rms(Solo,1,2830,2855));
    assert(Rms(Lost,0,3150,3175)>4*Rms(Assist,0,3150,3175));
    Check(Phase::Result,1);
    Check(Phase::Result,2,true);
    Check(Phase::Result,2,false);
    const auto Stuck=Check(Phase::First,1,false,1),Clear=Check(Phase::Second,1,false,2);
    assert(Rms(Stuck,0,1942,1970)>2*Rms(Clear,0,1942,1970));
    assert(Check(Phase::First,1,false,2)!=Stuck);
    assert(Check(Phase::Second,1,false,1)!=Clear);
    CheckRatchet();
}
