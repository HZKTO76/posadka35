// №63. Границы трёх сигналов, сохранение и исходы после решения в кассе.
#include "PosadkaSoloRun.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaChapters;
using namespace PosadkaSolo;
constexpr std::string_view Codes="123def";
int PickOf(char Code){return Code-(Code>='d' ? 'd':'1')+1;}

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

// Прерывание не может сохранить полкуплета, помощь после успеха
// подразумевает передачу микрофона, а возврат требует обещанного дуэта.
void Checkpoints(const Reading& Book,bool Refund)
{
    Previous Older;
    for (int Pick:{1,2,3}) for (bool Passed:{false,true})
    for (bool Shared:{false,true}) for (bool Assist:{false,true})
    {
        const Order Candidate{Pick,Passed,Shared,Assist};
        const bool Allowed=(Pick!=3 || Refund) && (!Shared || Passed) &&
            (!Passed || (!Assist && Pick!=3) || Shared);
        const auto Text=std::string("S63/")+char('0'+Pick)+char('0'+Passed)+
            char('0'+Shared)+char('0'+Assist)+"/"+Book.Encode();
        assert(Text.size()==106 && Candidate.Valid(Book)==Allowed);
        assert(Candidate.Save(Book,"prior")==(Allowed ? Text:"prior"));
        const Order Old{1,true,true};
        auto Restored=Old;
        Reading R;
        assert(Restored.Load(Text,R,Older)==Allowed);
        if (!Allowed) {assert(Restored==Old && R.Page==0);continue;}
        assert(Restored==Candidate && R.Encode()==Book.Encode());
        Take V;
        V.Begin(R,Restored);
        assert(V.Progress()==Candidate && V.Now==(Passed ? Phase::Verse:Phase::Count));
    }
}

void Journal()
{
    const std::string Prefix="R/K/E30/B29/L20/D28/S26/P35A3/0E/";
    const auto Full=Prefix+"111133133113211111211112133233332"+std::string(61,'1')+".";
    const auto Slot=Prefix.size()+63;
    for (char Tour:std::string_view("123abc")) for (char Code:Codes)
    {
        auto Text=Full;
        Text[Slot-2]='X';Text[Slot-1]=Tour;Text[Slot]=Code;
        const bool Refund=Tour=='a' || Tour=='c';
        const bool Allowed=Refund || PickOf(Code)!=3;
        Reading R;
        assert(Text.size()==128 && R.Decode(Text)==Allowed);
        if (!Allowed) {assert(!R.Page);continue;}
        assert(R.Result() && R.Encode()==Text && R.Choice[63]==PickOf(Code));
        const bool Mic=Code>='d',Stub=Tour>='a';
        assert(R.SharedMic==Mic && R.TicketStub==Stub && R.FullReel);
        if (Mic && Tour=='c') for (int I=0;I<94;++I)
        {
            if (I==63) continue;
            auto Bad=Text;
            Bad[Prefix.size()+I]=Code;
            // Лифт, причал и копия в финале тоже используют d/e/f.
            if ((I==79 && Code!='f') || I==83 || (I==93 && Code=='d'))
            {
                Reading Other;
                assert(Other.Decode(Bad) && Other.Encode()==Bad);
                assert(Other.SharedMic && Other.Choice[63]==PickOf(Code) && Other.TicketStub);
                assert(Other.Choice[I]==(I==93 ? 3:PickOf(Code)));
            }
            else assert(!R.Decode(Bad) && R.Encode()==Text);
        }
        while (R.Page>64) assert(R.Undo() && R.SharedMic==Mic);
        const auto Trust64=R.Friendship(),Pay=PickOf(Code);
        const auto Cash64=R.History().GarageDollars;
        assert(R.Undo() && !R.SharedMic && R.TicketStub==Stub && R.FullReel);
        assert(R.Friendship()==Trust64-(Pay==3));
        assert(R.History().GarageDollars==Cash64-(Pay==1 ? 100'000:0));
        if (Code=='1') Checkpoints(R,Refund);
        assert(R.Undo() && !R.TicketStub && R.FullReel && !R.SharedMic);
    }
}

void Watch(Take& V,int Hz,int Lines)
{
    assert(V.Audible() && V.Parts()==Lines);
    const auto Before=V.Now;
    for (int I=0;I<Lines*12*Hz/5;++I)
    {
        assert(V.Now==Before);
        V.Advance(1./Hz,0,false);
    }
    assert(V.Now!=Before);
}

void Recover(Take V,int Hz)
{
    const int Pick=V.Pick;
    const double Dt=1./Hz;
    assert(V.Now==Phase::Miss && V.Progress()==Order{Pick});
    Watch(V,Hz,1);assert(V.Now==Phase::Retry);
    auto Change=V;
    Change.Advance(Dt,2,false);
    assert(Change.Now==Phase::Choose && !Change.Progress().Active() && !Change.Hits);
    auto Again=V;
    Again.Advance(Dt,0,true);
    assert(Again.Now==Phase::Count && !Again.Hits && !Again.Shared && Again.Progress()==Order{Pick});
    V.Advance(Dt,1,false);
    assert(V.Now==Phase::Count && !V.Hits && !V.Shared && V.Assist);
    Watch(V,Hz,2);
    for (int I=0;I<36*Hz/5;++I)
    {
        assert(V.Now==Phase::Live && !V.Progress().Shared);
        V.Advance(Dt,0,false);
    }
    assert(V.Now==Phase::Verse && V.Hits==3 && (V.Progress()==Order{Pick,true,true,true}));
}

void Timing()
{
    Reading B;
    while (B.Page<63) assert(B.Record(1,true));
    B.TicketStub=true;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Duet:{false,true})
    {
        if (Pick==3 && !Duet) continue;
        const double Dt=1./Hz;
        Take V;
        V.Begin(B,{});
        Watch(V,Hz,3);assert(V.Now==Phase::Choose);
        V.Advance(Dt,Pick,false);
        Watch(V,Hz,2);Watch(V,Hz,2);
        assert(V.Now==Phase::Live && !V.T);
        // Считаем кадры от входа, без перестановки часов сцены. Нажимаем
        // на последнем зелёном кадре каждого из трёх окон.
        for (int Frame=1;Frame<=36*Hz/5;++Frame)
        {
            assert(V.Now==Phase::Live && V.Progress()==Order{Pick});
            const int I=V.Hits;
            const int Center=(9+24*I)*Hz/10,First=Center-Hz/5,Last=Center+Hz/5;
            const bool Tab=I==1 && Duet;
            assert(V.Window()==(Frame>First && Frame<=Last+1));
            if (Frame==First+1 || Frame==Last+1)
            {
                auto Hit=V;
                Hit.Advance(Dt,0,!Tab,Tab);
                assert(Hit.Now==Phase::Live && Hit.Hits==I+1);
                if (Frame==First+1)
                {
                    auto Early=V;
                    Early.T-=.00001;
                    Early.Advance(Dt,0,!Tab,Tab);
                    assert(Early.Now==Phase::Miss && Early.Hits==I);
                }
            }
            if (Frame==Center)
            {
                for (double Invalid:{-1.,0.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
                {
                    const auto Before=V;
                    V.Advance(Invalid,0,!Tab,Tab);
                    assert(V.T==Before.T && V.Clock==Before.Clock && V.Hits==I && V.Now==Phase::Live);
                }
                auto Chord=V;
                Chord.Advance(Dt,0,true,true);
                assert(Chord.Now==Phase::Miss && Chord.Hits==I);
                if (I!=1 || Pick==3)
                {
                    auto Wrong=V;
                    Wrong.Advance(Dt,0,Tab,!Tab);
                    assert(Wrong.Now==Phase::Miss && Wrong.Hits==I);
                }
            }
            const bool Press=Frame==Last+1;
            if (Press)
            {
                auto Miss=V;
                Miss.Advance(Dt,0,false);
                assert(Miss.Now==Phase::Miss && Miss.Hits==I);
                Recover(Miss,Hz);
            }
            V.Advance(Dt,0,Press && !Tab,Press && Tab);
            assert(V.Hits==I+int(Press));
        }
        assert(V.Now==Phase::Verse && (V.Progress()==Order{Pick,true,Duet}));
        Watch(V,Hz,4);Watch(V,Hz,3);
        assert(V.Ready());
        auto Change=V;
        Change.Advance(Dt,2,false);
        assert(Change.Now==Phase::Choose && !Change.Hits && Change.Progress()==Order{});
        V.Advance(Dt,1,false);
        assert(V.Now==Phase::Count && !V.Hits && V.Progress()==Order{Pick});
    }
}

std::array<int,11> Endings{};
int Trials=0;

// На границе −3 возврат сохраняет дуэт, на границе +3 открывает
// «Спелись». Доплата за платный сет сама по себе доверия не даёт.
int Finish(Reading B,int Score,int Cash,bool Hurt)
{
    while (B.Page<92) assert(B.Record(B.Page==91 ? 2:1,true));
    const bool Apart=Score<=-3,Sync=Score>=4,Funded=Cash>=2'000'000;
    const auto Past=B.History();
    assert(B.Friendship()==Score && Past.GarageDollars==Cash);
    assert(Past.Record==(Hurt ? Profile::Violent:Profile::Clean));
    assert(Past.Bond==(Apart ? Trust::Split:Sync ? Trust::InSync:Trust::Partners));
    int Bridge=0;
    for (int Captain:{1,2})
    {
        assert(B.Record(Captain,true));
        const int Count=Captain==1 || Apart ? 3:2;
        const auto Before=B.Encode();
        assert(B.OptionsNow().Count()==Count && !B.Record(Count+1,true));
        for (int Last=1;Last<=Count;++Last)
        {
            assert(B.Record(Last,true) && B.Decode(B.Encode()) && B.Result());
            const auto Outcome=*B.Result();
            const int Id=Apart ? Last+7:Captain==1 ? Last:Last==1 ? 4:Hurt ? 5:Sync && Funded ? 7:6;
            assert(int(Outcome.Id)==Id && Provisional(Outcome.Id)==Apart);
            assert(Outcome.MoneyForCar==((Id==4 || Id==5) && Funded));
            assert(Outcome.Adapted==(Apart || (Id==6 && Funded)));
            assert(B.Undo() && !B.Result() && B.Encode()==Before);
            if (Captain==2 && Last==2) Bridge=Id;
            ++Endings[Id];++Trials;
        }
        assert(B.Undo());
    }
    return Bridge;
}

void Paths()
{
    int Rows=0;
    std::puts("tour,stub,clip,plan,code63,trust_before,trust_after,violent,trust_final,fund_usd,bridge_2");
    for (int Tour:{1,2,3}) for (bool Stub:{false,true}) for (int Clip:{1,2})
    for (int Plan:{1,2,3}) for (int Base:{-3,3}) for (bool Hurt:{false,true})
    {
        Reading B;
        while (B.Page<62)
        {
            const int I=B.Page;
            const bool Second=I==45 || I==49 || I==50 || (Hurt && I==26) ||
                (Base<0 && (I==12 || I==22 || I==24)) || (Plan==1 && (I==53 || I==54));
            assert(B.Record(I==59 ? Plan:I==61 ? Clip:Second ? 2:1,true));
        }
        B.FullReel=Tour==3;
        assert(B.Record(Tour,true));B.TicketStub=Stub;
        assert(B.Decode(B.Encode()));
        const bool Refund=Stub && Tour!=2;
        const auto Before=B.Encode();
        const int Start=(Plan==1 ? 2'100'000:Plan==2 ? 1'450'000:1'900'000)-(Clip==2 ? 100'000:0);
        assert(B.OptionsNow().Count()==2+int(Refund) && B.Friendship()==Base-2 && B.History().GarageDollars==Start);
        for (char Code:Codes)
        {
            const int Pick=PickOf(Code);
            const bool Shared=Code>='d';
            if (Pick==3 && !Refund)
            {
                assert(!B.Record(Pick,true) && B.Encode()==Before);
                continue;
            }
            assert(B.Record(Pick,true));
            B.SharedMic=Shared;
            const int Cash=Start+(Pick==1 ? 100'000:0),Score=Base+(Pick==3);
            const auto Saved=Before.substr(0,Before.size()-1)+Code+".";
            assert(B.Encode()==Saved && B.Decode(Saved) && B.Page==64 && B.SharedMic==Shared);
            assert(B.History().GarageDollars==Cash && B.Friendship()==Score-2);
            const std::string_view Recall=B.Recall();
            const auto Echo=Pick==3 ? "у пульта":Shared ? "за камерой":Pick==1 ? "билета Лёхи":"за провод";
            assert(Recall.find(Echo)!=Recall.npos && Recall.find("Гош")==Recall.npos);
            assert((Recall.find("тысяч")!=Recall.npos)==(Pick==1));
            assert((Recall.find("напева")!=Recall.npos)==(Pick==2 && Shared));
            assert((Recall.find("вернули")!=Recall.npos)==(Pick==3));
            assert(B.Record(1,true) && B.Undo() && B.Encode()==Saved && B.SharedMic==Shared);
            const int Bridge=Finish(B,Score,Cash,Hurt);
            std::printf("%d,%d,%d,%d,%c,%d,%d,%d,%d,%d,%d\n",Tour,int(Stub),Clip,Plan,Code,Base-2,
                B.Friendship(),int(Hurt),Score,Cash,Bridge);
            assert(B.Undo() && B.Encode()==Before && !B.SharedMic && B.TicketStub==Stub);
            assert(B.Friendship()==Base-2 && B.History().GarageDollars==Start);
            ++Rows;
        }
    }
    for (int I=1;I<=10;++I) assert(Endings[I]>0);
    assert(Rows==672 && Trials==3648);
}
}

int main()
{
    Journal();Timing();Paths();
}
