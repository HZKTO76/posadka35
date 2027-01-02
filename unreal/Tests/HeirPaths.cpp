// №65. Повторы у диктофона, старые диски, два порога доверия и звонок в №83.
#include "PosadkaHeirRun.h"
#include "PosadkaCinemaRun.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaHeir;

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

Reading Book(int Copy,int Trust)
{
    Reading B;
    while (B.Page<65)
    {
        const int N=B.Page;
        const bool Second=N==45 || (Trust<0 && (N==49 || N==22 || N==24)) ||
            (Trust==-4 && N==12) || (N==50 && std::abs(Trust)==3);
        assert(B.Record(N==59 ? 3:Second ? 2:1,true));
    }
    B.CinemaCopy=Copy;
    assert(B.Friendship()==Trust && B.History().GarageDollars==2'000'000);
    return B;
}

void Journal(const Reading& B)
{
    Previous Older;
    auto Prior=B;
    assert(Prior.Undo() && !Prior.CinemaCopy);
    const PosadkaCinema::Order Film{3,3,true,3};
    const Order Retry{false,false,0,true};
    auto Saved=Retry;
    PosadkaCinema::Order Cinema;
    Reading R;
    assert(Saved.Load(Film.Save(Prior,""),R,Cinema,Older) && Cinema==Film && !Saved.Active());
    assert(R.Encode()==Prior.Encode());
    for (int Digits=0;Digits<256;++Digits)
    {
        const int A=Digits/64,H=Digits/16%4,P=Digits/4%4,M=Digits%4;
        const bool Legal=(A==1 && H<=1 && P<=B.OptionsNow().Count() && !M) ||
            (!A && !H && !P && M==1);
        const auto Text=std::string("H65/")+char('0'+A)+char('0'+H)+char('0'+P)+char('0'+M)+"/"+B.Encode();
        R=Prior;Cinema=Film;Saved=Retry;
        assert(Text.size()<=128 && Saved.Load(Text,R,Cinema,Older)==Legal);
        if (!Legal) {assert(R.Encode()==Prior.Encode() && Cinema==Film && Saved==Retry);continue;}
        assert(!Cinema.Active() && R.Encode()==B.Encode() && Saved.Save(R,"")==Text);
        Take V;
        V.Begin(R,Saved);
        assert(V.Progress()==Saved && V.Copy==B.CinemaCopy);
        assert(V.Now==(M ? Phase::Desk:P ? Phase::Copying:Phase::Choose));
    }
}

void Wait(Take& V,int Hz,int Lines,Phase Next)
{
    const auto Before=V.Now;
    const auto Saved=V.Progress();
    assert(V.Parts()==Lines);
    for (int I=0;I<Lines*12*Hz/5;++I)
    {
        assert(V.Now==Before && V.Audible() && V.Part()==I/(12*Hz/5) && V.Progress()==Saved);
        V.Advance(1./Hz,0,false);
    }
    assert(V.Now==Next && V.Audible()==(Next==Phase::Call) && !V.T && V.Progress()==Saved);
}

void Play(Take& V,int Hz,double At,bool Help,bool Good)
{
    assert(V.Now==Phase::Desk);
    const auto Saved=V.Progress();
    const double Dt=1./Hz;
    V.Advance(Dt,Help ? 1:0,!Help);
    assert(V.Now==Phase::Play && V.Assist==Help && !V.Pressed && V.Lock<0.);
    if (!Help && At>0.)
    {
        while (V.T+Dt<At) V.Advance(Dt,0,false);
        V.Advance(At-V.T,0,false);
        assert(V.Window()==Good);
        V.Advance(Dt,0,true);
        assert(V.Pressed && V.Hit==Good && !V.Window());
    }
    while (V.Now==Phase::Play)
    {
        assert(V.Progress()==Saved && !V.Audible());
        V.Advance(Dt,0,false);
    }
    assert(V.Now==(Good ? Phase::Found:Phase::Miss));
    assert(V.Heard==(Saved.Heard || Good) && V.Help==(Good ? Help:Saved.Help) && V.Missed==!V.Heard);
    assert(Good ? std::abs(V.Lock-At-(Help ? 0.:Dt))<1.e-6:V.Lock==-1.);
    Wait(V,Hz,Good ? 4:1,Good ? Phase::Choose:Phase::Desk);
}

void Timing(const Reading& B,int Hz)
{
    const double Dt=1./Hz;
    Take V;
    V.Begin(B,{});
    assert(V.Now==Phase::Entry && V.Copy==B.CinemaCopy);
    Wait(V,Hz,3,Phase::Desk);
    V.Advance(Dt,1,false);
    V.Advance(Dt,0,true,true);
    for (double At:{2.17-Dt,2.16999,2.17,2.4,2.63,2.63001,2.63+Dt})
    {
        auto W=V;
        Play(W,Hz,At,false,At>=2.17 && At<=2.63);
    }
    Play(V,Hz,0.,false,false);
    Play(V,Hz,2.4,true,true);
    V.Advance(Dt,0,false,true);
    Play(V,Hz,1.,false,false);
    V.Advance(Dt,0,false,true);
    assert(V.Now==Phase::Choose && V.Help);
    V.Advance(Dt,0,false,true);
    Play(V,Hz,2.4,false,true);
    for (int Pick:{1,2,3})
    {
        V.Advance(Dt,Pick,true);
        assert(V.Now==Phase::Choose && !V.Pick);
        V.Advance(Dt,Pick,false);
        if (Pick>B.OptionsNow().Count()) {assert(V.Now==Phase::Choose && !V.Pick);continue;}
        assert(V.Now==Phase::Copying && V.Pick==Pick);
        Wait(V,Hz,2,Phase::Call);
        Wait(V,Hz,3,Phase::Review);
        V.Advance(Dt,0,true,true);
        assert(V.Ready() && V.Pick==Pick);
        V.Advance(Dt,0,false,true);
        assert(V.Now==Phase::Choose && V.Heard && !V.Pick);
    }
}

void Resolve(Reading B,int Pick,int Tell,int Call)
{
    const auto Text=B.Encode();
    const int Trust=B.Friendship();
    assert(B.Record(Pick,true) && B.Page==66 && B.Friendship()==Trust+(Pick==3));
    const auto After=B.Encode();
    assert(B.Undo() && B.Encode()==Text && B.Decode(After));
    while (B.Page<92)
    {
        const int N=B.Page;
        assert(B.Record(N==66 ? Tell:N==82 ? Call:N==90 || N==91 ? 2:1,true));
        if (N==82)
        {
            assert(B.Decode(B.Encode()));
            const auto Word=Call==2 ? "Телефон отключили у окна":Pick==3 ? "один и тот же вдох":"голос за дверью";
            assert(std::string_view(B.Recall()).find(Word)!=std::string_view::npos);
        }
    }
    const int Score=Trust+(Pick==3)-(Tell==2 ? 2:0);
    assert(B.Friendship()==Score && B.History().GarageDollars==2'000'000);
    assert(B.Record(2,true) && B.Record(2,true) && B.Decode(B.Encode()));
    const int End=Score<=-3 ? 9:Score>=4 ? 7:6;
    assert(B.Result() && int(B.Result()->Id)==End);
    std::printf("%c,%d,%d,%d,%d,%d,%d\n","1ghi"[B.CinemaCopy],Trust,Pick,Tell,Call,Score,End);
}
}

int main()
{
    std::puts("code64,trust65,roma65,tell66,call82,trust_final,bridge_2");
    for (int Copy=0;Copy<4;++Copy) for (int Trust:{-4,-3,3,4})
    {
        const auto B=Book(Copy,Trust);
        if (Trust==3)
        {
            Journal(B);
            for (int Hz:{30,60,120}) Timing(B,Hz);
        }
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
            for (int Tell:{1,2}) for (int Call:{1,2}) Resolve(B,Pick,Tell,Call);
    }
}
