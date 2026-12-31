// №57 «Ровно восемь». Дорожка сцены и обратная связь от пальцев.
#include "../Source/Posadka35/PosadkaEightSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaEight;
using namespace PosadkaEight::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;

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

void Report(const Pcm& Out,const char* Name,int Variant)
{
    const int End=int(Out.size()/96);
    const double L=Rms(Out,0,0,End),R=Rms(Out,1,0,End);
    int Peak=0;
    for (int X:Out) Peak=std::max(Peak,std::abs(X));
    std::printf("%s,%d,%d,%d,%.2f,%.2f\n",Name,Variant,End,Peak,L,R);
    assert(End>20 && Out.size()==size_t(End*96));
    assert(L>85. && R>85. && Peak>1400 && Peak<25000);
    for (int Ch:{0,1})
        assert(!Rms(Out,Ch,0,4) && !Rms(Out,Ch,End-4,End));
}

void CheckTaps()
{
    for (bool Hit:{false,true})
    {
        assert(Tap(-1,Hit).empty() && Tap(8,Hit).empty());
        Pcm Prev;
        for (int I=0;I<8;++I)
        {
            const auto Out=Tap(I,Hit);
            assert(Tap(I,Hit)==Out && Out!=Prev);
            Report(Out,Hit ? "Hit":"Miss",I);
            assert(Out.size()<=170*96);
            for (int Ch:{0,1})
            {
                assert(Rms(Out,Ch,5,18)>500.);
                if (Hit)
                {
                    assert(!Rms(Out,Ch,60,87));
                    assert(Rms(Out,Ch,87,97)>1450.);
                }
                else assert(Rms(Out,Ch,30,51)>1700. && Rms(Out,Ch,96,115)>1300.);
            }
            Prev=Out;
        }
    }
}

// Проигрывание ответа начинается в кадре ввода. У последнего
// касания без ограничения времени следующий кадр уже в диалоге.
void CheckTransition(int Hz,int Misses)
{
    Take V;V.Misses=Misses;V.Cut(Phase::Count);
    int Presses=0;
    for (int F=0;F<6*Hz && V.Now==Phase::Count;++F)
    {
        const bool Press=Misses==2 ? F%(Hz/3)==0:
            (V.Hits<4 && int(std::lround(V.Centre()*Hz))==F%(3*Hz));
        const int Before=V.Serial;
        V.Advance(1./Hz,0,Press);
        if (!Press) {assert(V.Serial==Before);continue;}
        assert(V.Serial==Before+1 && V.Good && V.Last==Presses && !V.Broken);
        ++Presses;
    }
    assert(V.Now==Phase::Reply && Presses==8);
    if (Misses!=2) return;
    const auto Reply=Sound(V),Echo=Tap(V.Last,V.Good);
    assert(V.Last==7 && V.Since==0. && Reply.size()>Echo.size() && !Echo.empty());
    for (size_t I=0;I<Echo.size();++I)
        assert(std::abs(int(Reply[I])+int(Echo[I]))<30000);
}

Pcm Check(Take V,Phase P)
{
    constexpr const char* Names[]={"Idle","Entry","Ready","Lead","Count","Slip","Reply","Choose","Wait","Leave","Review"};
    static_assert(std::size(Names)==int(Phase::Review)+1);
    V.Cut(P);
    const auto Out=Sound(V);
    assert(Out.size()==size_t(V.DurationMs()*96));
    assert(V.Audible()==!Out.empty());
    if (Out.empty()) return {};
    V.T=.48;
    assert(Sound(V)==Out);
    Report(Out,Names[int(P)],P==Phase::Count ? V.Bar:int(V.Witness));
    if (P==Phase::Count)
    {
        assert(Out.size()==3*96000);
        for (int Beat=0;Beat<4;++Beat)
        {
            const int At=375+750*Beat;
            for (int Ch:{0,1})
            {
                const double Idle=Rms(Out,Ch,At-30,At);
                assert(Rms(Out,Ch,At,At+20)>3.*Idle);
            }
            Pcm Pulse(Out.size());
            Detail::Pulse(Pulse,At,4*V.Bar+Beat);
            const auto First=std::find_if(Pulse.begin(),Pulse.end(),[](auto S){return S!=0;});
            assert(First>=Pulse.begin()+96*At && First<Pulse.begin()+96*(At+1));
        }
    }
    return Out;
}
}

int main()
{
    std::puts("sample,variant,duration_ms,peak,rms_l,rms_r");
    CheckTaps();
    for (int Hz:{30,60,120}) for (int Misses:{0,1,2}) CheckTransition(Hz,Misses);
    for (auto P:{Phase::Idle,Phase::Entry,Phase::Ready,Phase::Lead,Phase::Slip,Phase::Reply,Phase::Choose,Phase::Review})
        Check({},P);
    Take V;
    const auto A=Check(V,Phase::Count);
    V.Bar=1;
    assert(Check(V,Phase::Count)!=A);
    V.Misses=2;
    V.Cut(Phase::Count);
    assert(Sound(V).empty());
    for (int Pick:{1,2})
    {
        V={};
        V.Pick=Pick;
        const auto P=Pick==1 ? Phase::Wait:Phase::Leave;
        const auto Far=Check(V,P);
        V.Witness=true;
        const auto Near=Check(V,P);
        assert(Rms(Far,0,3650,4090)>Rms(Near,0,3650,4090));
    }
}
