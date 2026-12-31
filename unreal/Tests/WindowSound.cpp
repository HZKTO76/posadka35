// №50. ./WindowSound > window-sound.csv. Только шумы из проекта.
#include "../Source/Posadka35/PosadkaWindowProps.h"
#include "../Source/Posadka35/PosadkaWindowSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaWindow;
using Pcm=std::vector<int16_t>;
constexpr const char* Names[]={"Idle","Entry","Ticket","Scan","Wrong","Proof","Choose","Answer","Review"};
constexpr int Length[]={0,8000,4000,160,4000,8000,0,8000,4000};
static_assert(std::size(Names)==std::size(Length) && std::size(Names)==int(Phase::Review)+1);

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const double X=Clip.at(2*N+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

void ClipInfo(const Take& V)
{
    const auto Clip=Foley::Sound(V);
    const int I=int(V.Now),Span=Length[I];
    assert(Clip.size()==size_t(Span)*96 && Clip==Foley::Sound(V));
    if (!Span) return;
    int Peak=0;
    for (int16_t Value:Clip) Peak=std::max(Peak,std::abs(int(Value)));
    const bool Scan=V.Now==Phase::Scan;
    const double Left=Rms(Clip,0,0,Span),Right=Rms(Clip,1,0,Span);
    std::printf("%d,%d,%d,%d,%d,%s,%d,%d,%.2f,%.2f\n",V.Deal,int(V.Stamped),int(V.Assisted),
        V.Pick,V.Row,Names[I],Span,Peak,Left,Right);
    assert(Peak>1650 && Peak<12000 && Left>115. && Right>115. && Left!=Right);
    for (int Ch:{0,1})
    {
        assert(!Rms(Clip,Ch,0,Scan ? 1:4) && !Rms(Clip,Ch,Span-4,Span));
        if (Scan)
        {
            assert(Rms(Clip,Ch,1,8)>270.);
            assert(Rms(Clip,Ch,30,80)>360.);
            assert(Rms(Clip,Ch,113,129)>180.);
        }
    }
}

void Movement()
{
    static_assert(Foley::SlideMs==160);
    Take V;V.Now=Phase::Scan;
    Pcm Slides[4];
    for (int Row=0;Row<4;++Row)
    {
        V.Row=Row;
        ClipInfo(V);
        Slides[Row]=Foley::Sound(V);
        for (int I=0;I<Row;++I) assert(Slides[I]!=Slides[Row]);
    }
    for (int Bad:{-1,4}) {V.Row=Bad;assert(Foley::Sound(V).empty());}
    for (int Hz:{30,60,120}) for (int Deal:{1,2,3}) for (int Key:{1,2}) for (int Row=0;Row<4;++Row)
    {
        V={};V.Deal=Deal;V.Row=Row;V.Cut(Phase::Scan);
        V.Advance(1./Hz,Key,false);
        const int Goal=std::clamp(Row+(Key==1 ? -1:1),0,3);
        assert(!V.Audible() && V.Row==Goal && V.Moving()==(Goal!=Row));
        if (Goal==Row) continue;
        assert(Foley::Sound(V)==Slides[Goal]);
        int Frames=1;
        while (V.Moving())
        {
            V.Advance(1./Hz,3,true);
            ++Frames;
            assert(V.Now==Phase::Scan && V.Row==Goal && Frames<=Hz);
        }
        assert(Frames==int(std::ceil(Take::Travel*Hz)) && V.Ruler()==Goal);
        V.Advance(1./Hz,0,true);
        assert(V.Now==(V.Target()==Goal ? Phase::Proof:Phase::Wrong));
    }
}
}

int main()
{
    std::puts("deal49,stamped,assisted,pick50,row,phase,duration_ms,peak,rms_l,rms_r");
    Movement();
    for (int Deal:{1,2,3}) for (bool Stamp:{false,true}) for (int Pick:{1,2,3})
    {
        Take V;
        V.Deal=Deal;V.Stamped=Stamp;V.Pick=Pick;V.Assisted=Pick==2;
        for (int I=0;I<int(std::size(Names));++I)
        {
            V.Now=Phase(I);
            if (V.Now==Phase::Scan) continue;
            assert(V.Audible()==bool(Length[I]));
            ClipInfo(V);
        }
    }
}
