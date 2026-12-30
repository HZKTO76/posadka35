// №34. Сохранение после запуска. Расхождение на №44 и память о нём в №46.
// Каждая строка CSV объединяет оба способа завести машину и три частоты кадров.
#include "PosadkaHomeRun.h"
#include "PosadkaCheckoutRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaHome;
namespace C=PosadkaChapters;
int Histories=0,Takes=0,Loads=0,Rejected=0,Longest=0,BookBytes=0;
int Routes=0,Finals=0,Talks=0,Tapes=0;

Reading Reload(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S) && R.Choice==B.Choice && R.Encode()==S);
    BookBytes=std::max(BookBytes,int(S.size()));
    return R;
}

Reading Before(int Call,int Rescue,bool Fight)
{
    Reading B;
    while (B.Page<33)
    {
        const int N=B.Page;
        int Pick=1;
        // Команда БПАН доступна по итогам сходки и второго куплета.
        if (N==7 || N==8 || N==11) Pick=3;
        if (N==12 || N==18) Pick=2;
        if (N==19) Pick=Call;
        if (N==20) Pick=Rescue;
        // Для мирной ветки задействуем все префиксы книги до №34.
        if (Fight)
        {
            if (N==26) Pick=2;
        }
        else
        {
            if (N==4 || N==5 || N==25 || N==26 || (N>=28 && N<=31)) Pick=3;
            if (N==23 || N==27 || N==32) Pick=2;
            if (N==23) B.WestPass=12;
            if (N==27) B.ShiftHelp=true;
            if (N==29) B.DawnEcho=true;
            if (N==30) {B.StepsLate=16;B.StepsTogether=true;}
            if (N==31) B.DelightsPass=true;
        }
        if (N==32) B.FairKey=true;
        assert(B.Record(Pick,true));
    }
    B.Relay32=!Fight;
    assert(B.OptionsNow().Count()==3 && B.FireLead()==(Call==3 && Rescue==3));
    return Reload(B);
}

struct Old
{
    bool Load(std::string_view S,Reading& B) const {return B.Decode(S);}
};

void Slots(const Reading& B,int Fired)
{
    auto Earlier=B;
    assert(Earlier.Undo());
    PosadkaCheckout::Journey J{B.Choice[33],false};
    Old Raw;
    const auto Prior=J.Save(Earlier,"");
    const auto Here=B.Encode();
    Drive V;
    V.Fired=Fired;
    const auto H=V.Save(B,Here);
    assert(H==(Fired==1 ? "H34/1/":"H34/2/")+Here && H.size()<=128);
    Longest=std::max(Longest,int(H.size()));
    assert(V.Save(Earlier,Prior)==Prior);
    V={};V.Begin();
    assert(V.Save(B,Here)==Here);
    Reading R;
    assert(V.Load(H,R,J,Raw) && !J.Active() && !V.Turning && !V.Stalled);
    assert(R.Encode()==Here && V.Fired==Fired && V.Distance(R,Road::Roma.X,Road::Roma.Y)==0.);
    ++Loads;
    const auto Bad=[&](std::string_view S)
    {
        assert(!V.Load(S,R,J,Raw) && R.Encode()==Here && V.Save(R,"")==H && !J.Active());
        ++Rejected;
    };
    for (size_t I=0;I<H.size();++I) Bad(H.substr(0,I));
    for (int I=0;I<6;++I)
    {
        auto Damaged=H;Damaged[I]='?';Bad(Damaged);
    }
    Bad("H34/0/"+Here);Bad("H34/3/"+Here);Bad(H+".");Bad("H34/2/"+H);
    Bad("H34/1/"+Prior);Bad("H34/1/"+Earlier.Encode());
    auto Later=B;assert(Later.Record(1,true));
    Bad("H34/2/"+Later.Encode());
    assert(V.Load(Prior,R,J,Raw) && !V.Active() && J.Active() && J.Choice==B.Choice[33]);
    assert(R.Encode()==Earlier.Encode() && V.Load(Here,R,J,Raw) && R.Encode()==Here && !J.Active());
}

void Play(const Reading& B,int Fired,int Choice,int Hz)
{
    const double Dt=1.f/Hz;
    const auto Frame=[Hz](int Ms){return (Ms*Hz+999)/1000;};
    Drive D;
    const auto First=B.First(19) ? Road::Roma:Road::Ash;
    assert(D.Distance(B,First.X,First.Y)==0. && D.Ash(B)!=B.First(19));
    D.Begin();
    D.Turn(Dt,true);
    assert(D.Stalled && !D.Fired && !D.Turning);
    D.Begin();
    for (int I=0;I<Frame(1520);++I) D.Turn(Dt,false);
    assert(D.Stalled && !D.Fired && !D.Turning);
    if (Fired==1)
    {
        D.Begin();
        const int Hit=Hz==120 ? Frame(1520)-1:Frame(1080);
        for (int I=0;I<Hit;++I) D.Turn(Dt,false);
        assert(D.Turning && Lit(D.T,Event::Start));
        D.Turn(Dt,true);
    }
    else {D.Stalled=false;D.Fired=2;}
    assert(!D.Ash(B) && !D.Stalled && D.Fired==Fired);
    Scene V;
    V.Begin(B,0);assert(!V.Active());
    V.Begin(B,D.Fired);
    assert(V.Help==(Fired==2) && V.Found==B.First(19) && V.Rescue==B.Extra(20));
    assert(V.Voice==B.FireLead() && V.Speaker()==Role::Tsarev && V.Cue()==Event::Arrival);
    const auto Wait=[&](int Count){for (int I=0;I<Count;++I) V.Step(Dt,0,false);};
    V.Step(std::numeric_limits<double>::quiet_NaN(),1,true);
    assert(V.Clock==0.);
    Wait(Frame(2400));assert(V.Now==Phase::Reply && V.Speaker()==Role::Utug);
    Wait(Frame(2600));assert(V.Now==Phase::Keys && V.Cue()==Event::Keys);
    Wait(Frame(2100));assert(V.Now==Phase::Plan && !V.Choice);
    V.Step(Dt,B.OptionsNow().Count()+1,false);assert(V.Now==Phase::Plan);
    V.Step(Dt,Choice,false);
    const int At=Choice==1 ? 1500:Choice==2 ? 1250:1750;
    assert(V.Now==Phase::Listen && Foley::CueMs(V.Cue())==At);
    // Раннее нажатие, возврат к плану и целиком пропущенное окно.
    Wait(Frame(At-220)-1);assert(!V.Window());
    V.Step(Dt,0,true);assert(V.Now==Phase::Miss && !V.Wrong);
    V.Step(Dt,1,false);assert(V.Now==Phase::Plan && !V.Choice);
    V.Step(Dt,Choice,false);
    Wait(Frame(At+220));assert(V.Now==Phase::Miss);
    const auto Again=[&]()
    {
        V.Step(Dt,0,true);assert(V.Now==Phase::Listen && !V.Wrong);
        Wait(Hz==120 ? Frame(At+220)-1:Frame(At-220));
        assert(V.Window());
        V.Step(Dt,0,true);
    };
    Again();
    if (Choice==3)
    {
        for (int Wrong:{1,3})
        {
            assert(V.Now==Phase::Match);
            V.Step(Dt,Wrong,false);assert(V.Now==Phase::Miss && V.Wrong);
            Again();
        }
        V.Step(Dt,2,false);
    }
    assert(V.Now==Phase::Report && !V.Wrong && V.Choice==Choice);
    Wait(Frame(2800));assert(V.Speaker()==Role::Host && V.Cue()==Event::Sofa);
    Wait(Frame(2800));assert(V.Speaker()==Role::Roma);
    Wait(Hz-1);assert(!V.Confirm());Wait(1);assert(V.Confirm());
    V.Step(Dt,1,false);assert(V.Now==Phase::Plan && !V.Choice && !V.Confirm());
    ++Takes;
}

int Endings(const Reading& B)
{
    int Mask=0;
    for (int Path:{0,1,2})
    {
        auto V=B;
        while (V.Page<92)
        {
            const int N=V.Page;
            const bool Apart=Path==2 && (N==49 || N==66 || N==76 || N==90 || N==91);
            assert(V.Record(N==59 ? (Path==1 ? 2:3):Apart ? 2:1,true));
        }
        for (int Site:{1,2})
        {
            auto Next=V;
            assert(Next.Record(Site,true));
            for (int I=1;I<=Next.OptionsNow().Count();++I)
            {
                auto F=Next;assert(F.Record(I,true));
                auto Copy=Reload(F);
                const auto End=Copy.Result();
                assert(End && F.Result() && End->Id==F.Result()->Id);
                assert(Copy.Undo() && Copy.Encode()==Next.Encode());
                Mask|=1<<(int(End->Id)-1);
                ++Finals;
            }
        }
    }
    return Mask;
}

int Continue(const Reading& B,int Pick)
{
    auto Shop=B;
    assert(Shop.Record(Pick,true));
    Shop=Reload(Shop);
    const bool Witness=B.Choice[20]==3 && Pick==2;
    const bool Voice=Pick==3;
    const bool Loan=B.Relay32 && B.Extra(33);
    assert(Shop.NeighbourWitness()==Witness && Shop.OptionsNow().Count()==2+int(Loan));
    assert(Shop.Record(Loan ? 3:1,true));
    while (Shop.Page<44) assert(Shop.Record(1,true));
    Shop=Reload(Shop);
    const auto O=Shop.OptionsNow();
    assert(O.Count()==2+int(Witness || Voice));
    if (Witness) assert(std::string_view(O.C).find("соседку")!=std::string_view::npos);
    if (Voice) assert(std::string_view(O.C).find("запись")!=std::string_view::npos);
    if (!Witness && !Voice) assert(!Shop.Record(3,true));
    int All=0;
    for (int Answer=1;Answer<=O.Count();++Answer)
    {
        auto Box=Shop;
        assert(Box.Record(Answer,true) && Box.Record(2,true));
        Box=Reload(Box);
        assert(Box.Page==46);
        const std::string_view Reply=Box.Recall();
        if (Answer==3)
        {
            assert(Reply.find(Witness ? "вмятину":"голос")!=Reply.npos);
            if (Witness) ++Talks; else ++Tapes;
        }
        assert((Box.History().Record==C::Profile::Violent)==(Answer==2 || B.Choice[26]==2));
        for (int Deal:{1,2})
        {
            auto Copy=Box;assert(Copy.Record(Deal,true));
            Copy=Reload(Copy);
            assert(Copy.Choice[46]==Deal);
            All|=Endings(Copy);
            while (Copy.Page>34) assert(Copy.Undo());
            assert(Copy.Encode()==B.Encode() && !Copy.NeighbourWitness());
            ++Routes;
        }
    }
    return All;
}
}

int main()
{
    int All=0;
    std::puts("call19,rescue20,fight26,exit33,ash,choices34,choice34,choices44,witness,loan35,continuations,end_mask");
    for (int Call:{1,2,3}) for (int Rescue:{1,2,3}) for (bool Fight:{false,true})
    for (int Exit:{1,2,3})
    {
        auto B=Before(Call,Rescue,Fight);
        assert(B.Record(Exit,true));
        B=Reload(B);
        ++Histories;
        assert(B.OptionsNow().Count()==2+int(Call==3 && Rescue==3));
        for (int Fired:{1,2}) Slots(B,Fired);
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        {
            for (int Hz:{30,60,120}) for (int Fired:{1,2}) Play(B,Fired,Pick,Hz);
            const int BeforeRoutes=Routes;
            const int Ends=Continue(B,Pick);
            All|=Ends;
            const bool Witness=Rescue==3 && Pick==2;
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",
                Call,Rescue,Fight,Exit,!B.First(19),B.OptionsNow().Count(),Pick,2+int(Witness || Pick==3),
                Witness,B.Relay32 && B.Extra(33),Routes-BeforeRoutes,Ends);
        }
    }
    std::fprintf(stderr,"HomePaths: %d histories, %d takes, %d loads, %d rejected, %d continuations, "
        "%d witnesses, %d tapes, %d endings, mask %x, %d H34 / %d book bytes\n",
        Histories,Takes,Loads,Rejected,Routes,Talks,Tapes,Finals,All,Longest,BookBytes);
    assert(All==1023 && Talks==18 && Tapes==6 && BookBytes==128);
}
