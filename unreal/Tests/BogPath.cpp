// №93. Запись в боксе. Проверяем решение до выхода из укрытия,
// шесть секунд после сдачи, прежние строки профиля и откат по странице.
#include "DeskReview.h"
#include "PosadkaSummitRun.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using PosadkaSummit::Take;
using P=PosadkaSummit::Phase;
using namespace PosadkaChapters;

Reading ProfileAt(int Plan,Trust Bond,int CaptainPick)
{
    auto B=DeskReview::Book(Plan);
    assert(B.Record(DeskReview::Choice(Plan),true));
    B.Answered=DeskReview::Path(Plan).Matched;
    assert(B.Record(CaptainPick,false) && B.Page==93);
    for (int I:{4,12,22,24,45,49,66,76})
    {
        if (B.History().Bond==Bond) break;
        B.Choice[I]=2;
    }
    assert(B.History().Bond==Bond && !B.BoxFeed && !B.HasBoxFeed() && !B.TrackNote());
    Reading R;
    assert(R.Decode(B.Encode()) && R.Encode()==B.Encode());
    return R;
}

void Replay(Take V)
{
    assert(V.Arrive() && V.Now==P::Arrival && V.T==0. && V.Pass && !V.Pick);
    assert(!V.Feed && !V.CanFeed() && !V.AtBog() && V.Delivery()==41);
}

void ProfileCheck(const Reading& Before,const Take& V)
{
    const auto Original=Before.Encode();
    auto Old=Original;
    Old.insert(Old.size()-1,1,char('0'+V.Pick));
    // Профиль, записанный до появления буквы b, остаётся побайтно тем же.
    Reading Legacy;
    assert(Legacy.Decode(Old) && Legacy.Encode()==Old && Legacy.Finished());
    assert(!Legacy.HasBoxFeed() && !Legacy.BoxFeed && !Legacy.TrackNote());
    auto B=Before;
    assert(B.Record(V.Pick,false) && B.Result() && Legacy.Result());
    const auto EndingId=Legacy.Result()->Id;
    assert(B.Result()->Id==EndingId && V.AtBog()==(EndingId==Ending::Bog));
    assert(B.Encode()==Old && !B.TrackNote());
    B.BoxFeed=V.AtBog() && V.Feed;
    auto Expected=Old;
    if (V.Feed) Expected[Expected.size()-2]='b';
    assert(B.Encode()==Expected && B.HasBoxFeed()==V.Feed);
    Reading Saved;
    assert(Saved.Decode(Expected) && Saved.Encode()==Expected && Saved.Result());
    assert(Saved.Result()->Id==EndingId && Saved.HasBoxFeed()==V.Feed && Saved.BoxFeed==V.Feed);
    const auto* Note=Saved.TrackNote();
    assert(bool(Note)==V.Feed);
    if (Note)
    {
        const auto Text=std::string_view(Note);
        const auto Part=V.Delivery()==42 ? "компьютере":V.Delivery()==43 ? "Рома получил":"адвокату";
        assert(Text.find(Part)!=std::string_view::npos);
    }
    if (!V.AtBog())
    {
        B.BoxFeed=true;
        assert(!B.HasBoxFeed() && !B.TrackNote() && B.Encode()==Old);
    }
    if (!V.AtTower())
    {
        // На мосту и при разрыве дуэта даже первый пункт не означает сдачу.
        auto Fake=Old;
        Fake[Fake.size()-2]='b';
        assert(!Saved.Decode(Fake) && Saved.Encode()==Old);
    }
    assert(Saved.Undo() && Saved.Page==93 && Saved.Encode()==Original && !Saved.Result());
    assert(!Saved.BoxFeed && !Saved.HasBoxFeed() && !Saved.TrackNote());
    assert(Saved.Record(V.Pick,false) && Saved.Encode()==Old);
}

int Run(const Reading& B,int Pick,bool RecordLine,int Hz)
{
    const double Dt=1./Hz;
    Take V;
    V.Begin(B);
    assert(V.Arrive() && V.Pass && V.Now==P::Arrival);
    for (int I=0;I<9*Hz;++I)
    {
        assert(!V.CanFeed() && !V.Feed && V.Now==P::Arrival);
        V.Advance(Dt,0,true,false);
    }
    if (V.SwitchBack()) {V.Pass=false;V.Cut(P::Select);}
    const bool Bog=V.AtTower() && Pick==1;
    assert(V.Now==P::Select && !V.CanFeed() && !V.Feed && !V.AtBog());
    assert(V.Decide(Pick,false,false) && V.CanFeed()==Bog && !V.CanAgree());
    for (const double Bad:{0.,-Dt,std::numeric_limits<double>::quiet_NaN()})
        assert(!V.Advance(Bad,0,true,false) && !V.Feed);
    // Включение, выключение и повторное включение. До 400 мс Enter
    // не принимается. Отмена и R из подтверждения гасят передачу.
    for (int K=0;K<3;++K)
    {
        V.Advance(Dt,0,true,false);
        assert(V.Feed==(Bog && K!=1) && !V.Decide(0,true,false));
    }
    Replay(V);
    assert(V.Decide(0,false,true) && V.Now==P::Select && !V.Feed && !V.CanFeed());
    assert(V.Decide(Pick,false,false) && !V.Feed);
    const int Cue=!RecordLine ? 41:!B.Extra(86) ? 42:B.Extra(91) ? 44:43;
    // Выбор должен пережить полный цикл ожидания подтверждения.
    for (int I=0;I<3*Hz;++I)
    {
        assert(V.CanAgree()==(I>=2*Hz/5));
        V.Advance(Dt,0,I==0 && (RecordLine || !Bog),false);
        assert(V.Now==P::Confirm && V.Feed==RecordLine && V.Delivery()==Cue);
    }
    assert(V.Decide(0,true,false) && V.Now==P::Answer && !V.CanFeed());
    int Answer=0,Stairs=0,Seen=0,Frames=0;
    while (V.Now!=P::LastFrame)
    {
        assert(++Frames<=30*Hz && V.Clock<50. && V.Pick==Pick && !V.CanFeed() && V.Feed==RecordLine);
        if (V.Now==P::Answer) ++Answer;
        if (V.Now==P::Stairs) ++Stairs;
        if (V.T==0.) Replay(V);
        if (V.AtBog())
        {
            assert(Bog && V.Now==P::Bog && !V.AtStairs() && V.Pass && !V.Loop());
            assert(V.Cue()==Cue && V.Duration()==6. && V.Speak().Actor<0);
            assert(Answer==6*Hz && Stairs==9*Hz && std::abs(V.BogTime()-Seen*Dt)<1.e-6);
            assert(!V.Decide(1,true,true));
            Replay(V);
            ++Seen;
        }
        V.Advance(Dt,0,true,false);
    }
    assert(Answer==6*Hz && Stairs==(V.AtTower() ? 9*Hz:0));
    assert(Seen==(Bog ? 6*Hz:0) && V.AtBog()==Bog && !V.Arrive() && V.Feed==RecordLine);
    if (Bog) assert(!V.AtStairs() && V.BogTime()==6. && !V.Advance(Dt,0,true,false));
    ProfileCheck(B,V);
    return Bog ? Cue:0;
}
}

int main()
{
    std::puts("hz,plan,roma,protocol,routes,quiet,local,roma_copy,case_copy,forged");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        int Runs=0,Count[4]{},Forged=0;
        for (auto Bond:{Trust::InSync,Trust::Partners,Trust::Split}) for (int CaptainPick:{1,2})
        {
            const auto B=ProfileAt(Plan,Bond,CaptainPick);
            const bool Tower=CaptainPick==1 && Bond!=Trust::Split;
            for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
            {
                const bool Bog=Tower && Pick==1;
                assert(Run(B,Pick,false,Hz)==(Bog ? 41:0));
                ++Runs;
                Forged+=!Tower;
                if (!Bog) continue;
                ++Count[0];
                const int Cue=Run(B,Pick,true,Hz);
                assert(Cue>=42 && Cue<=44);
                ++Count[Cue-41];
                ++Runs;
            }
        }
        const bool Roma=DeskReview::Path(Plan).Roma,Protocol=DeskReview::Choice(Plan)==3;
        assert(Runs==18 && Forged==10 && Count[0]==2 && Count[!Roma ? 1:Protocol ? 3:2]==2);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Roma,Protocol,Runs,Count[0],Count[1],Count[2],Count[3],Forged);
    }
}
