// №68. Три входа эфира, обещание Антону и развилки после двух ударов.
// Из unreal/ с C++20 и -ISource/Posadka35. Результат в left-paths.csv.
#include "PosadkaLeftRun.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaLeft;
using std::string_view;

struct Counts
{
    int Histories=0,Listens=0,Wrong=0,Denied=0,Calls=0,Manual=0,Assist=0;
    int Gate=0,Bell=0,Priority=0,Resumes=0,Malformed=0,Finals=0;
    std::array<unsigned,10> Endings{};
    bool operator==(const Counts&) const=default;
};

struct Prior
{
    bool Pending=false;
    bool Load(string_view S,Reading& B) {return B.Decode(S);}
};

Reading Checkpoint(const Reading& B)
{
    Reading R;
    assert(R.Decode(B.Encode()) && R.Encode()==B.Encode());
    return R;
}

void Damaged(const Reading& B,Counts& C)
{
    Reading To;
    assert(To.Record(1,true));
    const std::string Before=To.Encode();
    const Order Live{true,7,Input(B),1,true,true,true};
    Order Slot=Live;
    Prior Old{true};
    auto Reject=[&](const std::string& S)
    {
        assert(!Slot.Load(S,To,Old));
        assert(Slot==Live && Old.Pending && To.Encode()==Before);
        ++C.Malformed;
    };
    const auto Save=Live.Save(B,"");
    for (size_t I=0;I<Save.size();++I) Reject(Save.substr(0,I));
    Reject(Save+"1");
    for (auto Bad:{"010000","100000","210000","740000","700000","801000","700002","7z0000"})
        Reject(std::string("L68/")+Bad+"/"+B.Encode());
    const auto Head=Save.substr(0,6);
    for (auto Bad:{"0001","0100","0010","2110","2101","1101","1011","4100"})
        Reject(Head+Bad+"/"+B.Encode());
    if (B.OptionsNow().Count()<3) Reject(Head+"3100/"+B.Encode());
    Reject("L68/7"+std::to_string(Input(B)%3+1)+"1100/"+B.Encode());
    Reading Other=B;
    assert(Other.Undo());
    Reject(Save.substr(0,11)+Other.Encode());
    assert(Other.Record(1,true) && Other.Record(1,true));
    Reject(Save.substr(0,11)+Other.Encode());
    assert(Slot.Load(B.Encode(),To,Old) && !Slot.Active() && To.Encode()==B.Encode());
}

Take Resume(const Reading& B,const Take& V,Phase Expected,Counts& C)
{
    const Order Saved=V.Progress();
    Prior Old{true};
    Reading Back;
    Order Slot;
    assert(Slot.Load(Saved.Save(B,""),Back,Old) && Slot==Saved && !Old.Pending);
    assert(B.Encode()==Back.Encode());
    Take T;
    T.Begin(Back,Slot);
    assert(T.Now==Expected && T.Progress()==Saved && T.Playing==Saved.Track);
    assert(T.Told==V.Told && T.Match==V.Match && T.Gate==V.Gate && T.Bell==V.Bell);
    ++C.Resumes;
    return T;
}

void Wait(Take& V,int Hz,Phase Next)
{
    for (int I=0;V.Now!=Next && I<12*Hz;++I) V.Advance(1./Hz,0,false);
    assert(V.Now==Next);
}

// Каждый ответ, включая помощь, должен вести к №69 и дальше.
// Две версии разговора в машине, два решения на показе и оба пути развязки.
void Follow(const Reading& B,int Pick,Counts& C)
{
    auto Next=B;
    assert(Next.Record(Pick,true) && Next.Page==69);
    const auto Echo=string_view(Checkpoint(Next).Recall());
    const char* Cue=Pick==2 ? "Позвонил":Pick==1 ? "рифму":B.Extra(12) ? "бубенца":"ворота";
    assert(Echo.find(Cue)!=Echo.npos);
    for (int Trust:{1,2}) for (int City:{1,2})
    {
        auto R=Next;
        assert(R.Record(Trust,true));
        const string_view Anton=R.Recall();
        const char* Expected=B.First(66) ? (Trust==1 ? "громкую":"Бпанчик знает"):
            (Trust==1 ? "экраном вниз":"черновиках");
        assert(Anton.find(Expected)!=Anton.npos);
        assert(R.Record(City,true));
        while (R.Page<92)
        {
            const bool Dispute=R.Page==76 || R.Page==90 || R.Page==91;
            assert(R.Record(Dispute && R.Choice[4]==2 ? 2:1,true));
        }
        for (int Deal:{1,2})
        {
            auto Final=R;
            assert(Final.Record(Deal,true));
            const int N=Final.OptionsNow().Count();
            assert(N>=2);
            for (int D=1;D<=N;++D)
            {
                auto End=Final;
                assert(End.Record(D,true) && End.Finished());
                const auto Outcome=Checkpoint(End).Result();
                assert(Outcome && int(Outcome->Id)>=1 && int(Outcome->Id)<=10);
                ++C.Endings[int(Outcome->Id)-1];
                ++C.Finals;
            }
        }
    }
    assert(Next.Undo() && Next.Encode()==B.Encode());
}

void CheckBeat(Take V,int Hz)
{
    // Границы ловим до и после первого и последнего доступного кадра.
    const double Dt=1./Hz;
    for (int Tick=1;Tick<=2*Hz;++Tick)
    {
        auto Press=V;
        Press.Advance(Dt,0,true);
        const bool Hit=double(Tick-1)/Hz>=1.42 && double(Tick-1)/Hz<=1.78;
        assert(V.Window()==Hit);
        if (Press.Window()) assert(!Press.Rejected);
        assert((Press.Now==Phase::Reply)==Hit && Press.Sent==Hit && Press.Missed!=Hit);
        assert(!Press.Assist && (Hit || Press.Early==(double(Tick)/Hz<1.6)));
        V.Advance(Dt,0,false);
    }
    for (double Edge:{1.419,1.42,1.78,1.781})
    {
        auto Press=V;
        Press.T=Edge;
        const bool Lit=Press.Window();
        assert(Lit==(Edge>=1.42 && Edge<=1.78));
        Press.Advance(.1,0,true);
        assert(Press.Sent==Lit);
    }
    auto Late=V;
    Late.Missed=true;
    for (int Frame=1; Frame<=2*Hz; ++Frame)
    {
        Late.Advance(Dt,Frame==1 ? 3:0,false);
        assert(Late.Sent==(Frame==2*Hz));
    }
    assert(Late.Assist && Late.Now==Phase::Reply);
    const auto Before=V.Progress();
    V.Advance(Dt,3,false);
    assert(!V.Auto && V.Progress()==Before);
    V.Advance(Dt,0,false,true);
    assert(V.Now==Phase::Choose && !V.Pick && !V.Missed);
}

void Reply(const Reading& B,Take V,int Hz,int Pick,bool Help,Counts& C)
{
    const auto Selected=V.Progress();
    const double Dt=1./Hz;
    V.Advance(Dt,Pick,false);
    assert(V.Now==Phase::Verse && V.Pick==Pick);
    V=Resume(B,V,Phase::Verse,C);
    if (Pick==2)
    {
        Wait(V,Hz,Phase::Reply);
        assert(V.Sent && !V.Missed && !V.Assist && string_view(V.Say().Id)=="m68_phone");
        assert(string_view(V.Say(2).Id)=="m68_lie");
        assert(string_view(V.Say(3).Id)==(B.First(66) ? "m68_inside":"m68_afraid"));
        ++C.Calls;
    }
    else
    {
        if (Pick==3)
        {
            assert(string_view(V.Say(1).Id)==(V.Bell ? "m68_bell":"m68_gate"));
            const auto Mark=V.Say(2);
            assert(Mark.Silent && string_view(Mark.Text)==(V.Bell ? Chime.Text:Doors.Text));
            C.Gate+=V.Gate;C.Bell+=V.Bell;C.Priority+=V.Bell && B.Extra(67);
        }
        else assert(string_view(V.Say(2).Id)=="m68_roof");
        Wait(V,Hz,Phase::Beat);
        if (Help)
        {
            // Промах, новый круг, перезагрузка и помощь без повторного выбора.
            for (int I=0;I<12*Hz/5;++I) V.Advance(Dt,0,false);
            assert(V.Now==Phase::Beat && V.Missed && !V.Sent && !V.T);
            V=Resume(B,V,Phase::Verse,C);
            Wait(V,Hz,Phase::Beat);
            V.Advance(Dt,3,false);
            assert(V.Auto && !V.Sent);
            for (int I=2; I<=8*Hz/5; ++I)
            {
                V.Advance(Dt,0,false);
                assert(V.Sent==(I==8*Hz/5));
            }
            assert(V.Assist && V.Missed);
            ++C.Assist;
        }
        else
        {
            CheckBeat(V,Hz);
            for (int I=1;I<=8*Hz/5;++I) V.Advance(Dt,0,I==8*Hz/5);
            assert(!V.Assist && !V.Missed);
            ++C.Manual;
        }
        assert(V.Sent && V.Now==Phase::Reply && !V.Audible() && string_view(V.Say().Text)==Roof.Text);
    }
    V=Resume(B,V,Phase::Reply,C);
    Wait(V,Hz,Phase::Review);
    assert(V.Ready() && !V.Audible() && V.Pick==Pick);
    Follow(B,Pick,C);
    V.Advance(Dt,0,false,true);
    assert(V.Now==Phase::Choose && V.Progress()==Selected);
}

void Listen(const Reading& B,int Hz,Counts& C)
{
    const double Dt=1./Hz;
    Take V;
    V.Begin(B,{});
    assert(V.Now==Phase::Entry && string_view(V.Say().Id)==(B.First(66) ? "m68_cover":"m68_lost"));
    assert(V.Match==(B.First(67) ? 3:B.Extra(67) ? 2:1));
    assert(V.Bell==B.Extra(12) && V.Gate==(!V.Bell && B.Extra(67)));
    Wait(V,Hz,Phase::Desk);
    V.Advance(Dt,0,true);
    assert(!V.Found() && V.Rejected);
    // Сначала оба чужих входа. Принять решение, не дослушав, нельзя.
    for (int J:{1,2,0})
    {
        const int Track=(V.Match-1+J)%3+1;
        const auto PriorState=V.Progress();
        V.Advance(Dt,Track,false);
        assert(V.Now==Phase::Listen && V.Playing==Track && V.Progress()==PriorState);
        const char* Right=B.First(67) ? "m67_reply":B.Extra(67) ? "m67_gate":"m67_thanks";
        const auto Line=V.Say();
        assert(!Line.Silent && string_view(Line.Id)==(J==1 ? "m67_line":J==2 ? "m67_cousin":Right));
        assert(Line.Actor==(J==1 ? Voice::Engineer:J==2 ? Voice::Bpanchik:Voice::Utug));
        for (int I=1;I<24*Hz/5;++I)
        {
            V.Advance(Dt,Track%3+1,true);
            assert(V.Now==Phase::Listen && V.Playing==Track && V.Progress()==PriorState);
        }
        assert(V.Say().Actor==Voice::Tsarev);
        const auto Back=Resume(B,V,Phase::Desk,C);
        assert(Back.Progress()==PriorState);
        V.Advance(Dt,0,false);
        assert(V.Now==Phase::Desk && V.Track==Track && V.Heard==(PriorState.Heard|(1<<(Track-1))));
        V=Resume(B,V,Phase::Desk,C);
        V.Advance(Dt,0,true);
        ++C.Listens;
        if (J)
        {
            assert(V.Now==Phase::Desk && V.Rejected && !V.Found());
            ++C.Wrong;
        }
    }
    assert(V.Now==Phase::Choose && V.Found() && V.Heard==7);
    const bool Third=V.Bell || V.Gate;
    assert(B.OptionsNow().Count()==2+int(Third));
    if (!Third)
    {
        V.Advance(Dt,3,false);
        assert(V.Now==Phase::Choose && !V.Pick);
        ++C.Denied;
    }
    Reply(B,V,Hz,2,false,C);
    for (bool Assist:{false,true})
    {
        Reply(B,V,Hz,1,Assist,C);
        if (Third) Reply(B,V,Hz,3,Assist,C);
    }
}

Counts Run(int Hz)
{
    Counts C;
    for (int Sound:{1,2,3}) for (int Anton:{1,2}) for (int Meet:{1,2,3}) for (int Past:{0,1,2,3})
    {
        Reading B;
        while (B.Page<68)
        {
            const int N=B.Page;
            int Pick=1;
            if (N==12) Pick=Sound;
            if (N==66) Pick=Anton;
            if (N==67) Pick=Meet;
            if ((N==4 || N==22 || N==24 || N==49) && Past==3) Pick=2;
            if ((N==26 && Past==1) || (N==59 && Past==2)) Pick=2;
            if (N==45 && Meet==3) Pick=3;
            assert(B.Record(Pick,true));
            if (N==41 && Meet==3) B.JointCall=true;
        }
        ++C.Histories;
        Damaged(B,C);
        Listen(Checkpoint(B),Hz,C);
    }
    assert(C.Assist==C.Manual && C.Denied && C.Priority && C.Bell && C.Gate);
    for (auto N:C.Endings) assert(N);
    return C;
}
}

int main()
{
    Counts Prev;
    std::puts("hz,histories,listens,wrong_inputs,denied_third,calls,manual,assisted,gate,bell,bell_over_gate,"
              "resumes,malformed,finals,ending1,ending2,ending3,ending4,ending5,ending6,ending7,ending8,ending9,ending10");
    for (int Hz:{30,60,120})
    {
        const auto C=Run(Hz);
        if (Hz!=30) assert(C==Prev);
        Prev=C;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Histories,C.Listens,C.Wrong,
                    C.Denied,C.Calls,C.Manual,C.Assist,C.Gate,C.Bell,C.Priority,C.Resumes,C.Malformed,C.Finals);
        for (auto N:C.Endings) std::printf(",%u",N);
        std::puts("");
    }
}
