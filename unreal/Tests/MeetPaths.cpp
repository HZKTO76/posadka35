// №67. Доступ к подъёмнику, итоги замера и две версии сигнала в №68.
// c++ -std=c++20 -O2 -UNDEBUG -ISource/Posadka35 Tests/MeetPaths.cpp -o Saved/MeetPaths
#include "PosadkaMeetRun.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaMeet;
using std::string_view;

struct Counts
{
    int Histories=0,Trials=0,DeniedCup=0,DeniedLift=0;
    int Confirmed=0,Followups=0,Gate=0,Bell=0,Finals=0;
    std::array<unsigned,10> Endings{};
    bool operator==(const Counts&) const=default;
};

Reading Checkpoint(const Reading& B)
{
    Reading Next;
    const auto Save=B.Encode();
    assert(Next.Decode(Save) && Next.Encode()==Save);
    return Next;
}

// Старое сохранение без префикса M67 делегируем предыдущему слою.
struct Prior
{
    bool Active=false;
    bool Load(string_view S,Reading& B) {return B.Decode(S);}
};

void Damaged(const Reading& B)
{
    Prior P{true};
    Reading To;
    assert(To.Record(1,true));
    const std::string Before=To.Encode();
    const Order Live{true,true,true,true,true,45,1};
    Order O=Live;
    auto Reject=[&](const std::string& S)
    {
        assert(!O.Load(S,To,P));
        assert(O==Live && P.Active && To.Encode()==Before);
    };
    const auto Save=Live.Save(B,"");
    for (size_t I=0;I<Save.size();++I) Reject(Save.substr(0,I));
    Reject(Save+"1");
    for (const char* State:{"4000","0200","2020","0001","1002","2011","3112","2104","2x00"})
        Reject(std::string("M67/")+State+"/"+B.Encode());
    if (!B.CrewLift()) Reject("M67/2003/"+B.Encode());
    Reading Wrong=B;
    assert(Wrong.Undo());
    Reject("M67/2001/"+Wrong.Encode());
    assert(Wrong.Record(1,true) && Wrong.Record(1,true));
    Reject("M67/2001/"+Wrong.Encode());
    assert(O.Load(B.Encode(),To,P) && !O.Active() && To.Encode()==B.Encode());
}

Take Resume(const Reading& B,const Take& V,Phase Expected)
{
    const Order Saved=V.Progress();
    Prior P{true};
    Reading Back;
    Order O;
    assert(O.Load(Saved.Save(B,""),Back,P) && Saved==O && !P.Active && B.Encode()==Back.Encode());
    Take T;
    T.Begin(Back,O);
    assert(T.Now==Expected && T.Told==V.Told && T.Lift==V.Lift);
    return T;
}

void Until(Take& V,int Hz,Phase Next)
{
    for (int I=0;V.Now!=Next && I<20*Hz;++I) V.Advance(1./Hz,0,false);
    assert(V.Now==Next);
}

void Finale(const Reading& B,Counts& C)
{
    assert(B.Page==69);
    Reading Last=B;
    while (Last.Page<92)
    {
        // В варианте с тремя ссорами Утюг не мирится с Царёвым и после сходки.
        const bool Dispute=Last.Page==76 || Last.Page==90 || Last.Page==91;
        assert(Last.Record(Dispute && Last.Choice[4]==2 ? 2:1,true));
    }
    for (int Pick:{1,2})
    {
        Reading Path=Last;
        assert(Path.Record(Pick,true));
        const int Count=Path.OptionsNow().Count();
        assert(Count>=2);
        for (int D=1;D<=Count;++D)
        {
            Reading End=Path;
            assert(End.Record(D,true) && End.Finished());
            const auto Result=Checkpoint(End).Result();
            assert(Result && int(Result->Id)>=1 && int(Result->Id)<=10);
            ++C.Endings[int(Result->Id)-1];
            ++C.Finals;
        }
    }
}

void Follow(const Reading& B,int Pick,Counts& C)
{
    Reading Next=B;
    assert(Next.Record(Pick,true) && Next.Page==68);
    ++C.Confirmed;
    const bool Bell=B.Extra(12),Gate=Pick==3 && !Bell;
    const auto Line=string_view(Next.Recall());
    assert(Line.find(Pick==1 ? "обняли":Pick==2 ? "приз":"запись у ворот")!=Line.npos);
    const auto Options=Next.OptionsNow();
    assert(Options.Count()==2+int(Gate || Bell));
    if (Gate || Bell) assert(string_view(Options.C).find(Bell ? "звон":"стука")!=Line.npos);
    for (int D=1;D<=3;++D)
    {
        auto After=Checkpoint(Next);
        if (D>Options.Count())
        {
            assert(!After.Record(D,true) && After.Encode()==Next.Encode());
            continue;
        }
        assert(After.Record(D,true) && After.Page==69);
        const string_view Echo=After.Recall();
        assert(Echo.find(D==1 ? "рифму":D==2 ? "Позвонил":Gate ? "ворота":"бубенца")!=Echo.npos);
        ++C.Followups;
        C.Gate+=D==3 && Gate;
        C.Bell+=D==3 && Bell;
        Finale(Checkpoint(After),C);
        assert(After.Undo() && After.Encode()==Next.Encode());
        assert(After.Undo() && After.Encode()==B.Encode());
    }
}

void Play(const Reading& B,int Hz,int Target,Counts& C)
{
    ++C.Trials;
    const double Dt=1./Hz;
    Take V;
    V.Begin(B,{});
    assert(V.Now==Phase::Entry && string_view(V.Say().Id)==(B.First(66) ? "m67_told":"m67_quiet"));
    Until(V,Hz,Phase::Dial);
    V=Resume(B,V,Phase::Dial);
    const bool Assist=Target<0;
    if (Assist)
    {
        V.Advance(Dt,0,true);
        assert(V.Now==Phase::Miss && V.Missed);
        Until(V,Hz,Phase::Dial);
        V=Resume(B,V,Phase::Dial);
        V.Advance(Dt,3,false);
    }
    else for (int I=0;I<Target;I+=5) V.Advance(Dt,1,false);
    for (int I=0;I<2*Hz;++I) V.Advance(Dt,0,false);
    V.Advance(Dt,0,Target!=0,Target==0);
    assert(V.Measured==(Target!=0) && V.Assist==Assist && V.Height==std::abs(Target));
    V=Resume(B,V,Phase::Mark);
    assert(string_view(V.Say(2).Id)==(B.CrewLift() ? "m67_lift":"m67_stock"));
    Until(V,Hz,Phase::Choose);
    for (int D:{1,2,3})
    {
        Take T=V;
        T.Advance(Dt,D,false);
        if ((D==2 && !V.Measured) || (D==3 && !B.CrewLift()))
        {
            assert(T.Now==Phase::Choose && T.Progress()==V.Progress());
            C.DeniedCup+=D==2;
            C.DeniedLift+=D==3;
            T.Advance(Dt,1,false);
            assert(T.Now==Phase::Answer && T.Pick==1);
            continue;
        }
        assert(T.Now==Phase::Answer && T.Pick==D);
        T=Resume(B,T,Phase::Answer);
        Until(T,Hz,Phase::Review);
        Follow(B,T.Pick,C);
        T.Advance(Dt,0,false,true);
        assert(T.Now==Phase::Choose && T.Progress()==V.Progress());
    }
}

Counts Run(int Hz)
{
    Counts C;
    for (int Key:{1,2,3})
    for (int Credits:{1,2,3})
    for (int Tool:{1,2,3})
    for (int Promise:{1,2})
    for (int Bell:{1,3})
    for (int Past:{0,1,2,3})
    {
        if (Tool==3 && Credits==2) continue; // без титров нет эфира на аванс
        Reading Start;
        while (Start.Page<67)
        {
            const int N=Start.Page;
            int Pick=1;
            switch (N)
            {
            case 4:case 22:case 24:case 49:Pick=Past==3 ? 2:1;break;
            case 12:Pick=Bell;break;
            case 26:Pick=Past==1 ? 2:1;break;
            case 45:Pick=Key;break;
            case 50:Pick=Credits==3 ? 2:1;break;
            case 51:Pick=Credits;break;
            case 52:Pick=Tool;break;
            case 59:Pick=Past==2 ? 2:1;break;
            case 66:Pick=Promise;break;
            }
            assert(Start.Record(Pick,true));
            if (N==41 && Key==3) Start.JointCall=true;
        }
        const auto B=Checkpoint(Start);
        const bool Lift=Key==3 && Credits!=2 && Tool!=2;
        assert(B.CrewLift()==Lift && B.OptionsNow().Count()==2+int(Lift));
        ++C.Histories;
        Damaged(B);
        for (int Drop:{0,45,50,-45}) Play(B,Hz,Drop,C);
    }
    for (auto N:C.Endings) assert(N);
    assert(C.DeniedCup && C.DeniedLift && C.Bell && C.Gate);
    return C;
}
}

// Имитируем E с каждого кадра затухания. Подсказка ещё не зелёная,
// пока скорость кузова достигает 2 мм/с или зазор достигает 0,4 мм.
static void Measurement(int Hz)
{
    using namespace PosadkaMeet;
    const double Dt=1./Hz;
    for (int Target:{40,45,50,55})
    {
        Take V;
        V.Entered=true;
        V.Cut(Phase::Dial);
        for (int I=0;I<Target/5;++I) V.Advance(Dt,1,false);
        assert(V.Target==Target && !V.Still());
        for (int I=0;I<2*Hz;++I)
        {
            auto Press=V;
            Press.Advance(Dt,0,true);
            assert(Press.Measured==V.Window());
            if (!V.Still()) assert(Press.Hasty && Press.Error==3);
            else if (!V.Window()) assert(Press.Error==(Target==40 ? 1:2));
            else assert(Press.Height==Target && Press.Now==Phase::Mark);
            V.Advance(Dt,0,false);
        }
        assert(V.Still() && V.Window()==(Target==45 || Target==50));
    }
}

int main()
{
    for (int Hz:{30,60,120}) Measurement(Hz);
    Counts Previous;
    std::puts("hz,histories,trials,denied_cup,denied_lift,confirmed,followups,gate,bell,finals,"
              "ending1,ending2,ending3,ending4,ending5,ending6,ending7,ending8,ending9,ending10");
    for (int Hz:{30,60,120})
    {
        const auto C=Run(Hz);
        if (Hz!=30) assert(Previous==C);
        Previous=C;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Histories,C.Trials,C.DeniedCup,
                    C.DeniedLift,C.Confirmed,C.Followups,C.Gate,C.Bell,C.Finals);
        for (auto N:C.Endings) std::printf(",%u",N);
        std::puts("");
    }
}
