// №93. Утюг берёт заказ. Окно передачи маршрута, повтор, старые
// сохранения и отсутствие следа при прерывании до последнего кадра.
#include "DeskReview.h"
#include "PosadkaSummitRun.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaChapters;
using PosadkaSummit::Take;
using P=PosadkaSummit::Phase;

struct Counts
{
    int Routes=0,Trials=0,Accepted=0,Resets=0,Rejected=0;
};

Reading Book(int Plan,Trust Bond,int CaptainPick)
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
    assert(B.History().Bond==Bond && !B.SharedRun && !B.HasSharedRun() && !B.TrackNote());
    Reading R;
    assert(R.Decode(B.Encode()) && R.Encode()==B.Encode());
    return R;
}

std::string Finished(const Reading& B,char Choice)
{
    auto S=B.Encode();
    S.insert(S.size()-1,1,Choice);
    return S;
}

void Undo(Reading R,const Reading& Before)
{
    assert(R.Undo() && R.Page==93 && !R.Result() && R.Encode()==Before.Encode());
    assert(!R.SharedRun && !R.BoxFeed && !R.TrackNote() && !R.Choice[93]);
    assert(R.Record(2,false) && R.Encode()==Finished(Before,'2') && !R.TrackNote());
}

void Saved(const Reading& Before,const Take& V)
{
    assert(V.Now==P::LastFrame && !V.CanShare());
    Reading R=Before;
    assert(R.Record(V.Pick,false));
    R.SharedRun=V.AtStay() && V.ShareRun;
    const auto Old=Finished(Before,char('0'+V.Pick));
    const auto Line=V.ShareRun ? Finished(Before,'c'):Old;
    assert(R.Encode()==Line && R.Result() && (R.Result()->Id==Ending::Sacrifice)==V.AtStay());
    Reading Restored;
    assert(Restored.Decode(Line) && Restored.Encode()==Line && Restored.Result());
    assert(Restored.Result()->Id==R.Result()->Id && Restored.Choice[93]==V.Pick);
    assert(Restored.HasSharedRun()==V.ShareRun && Restored.SharedRun==V.ShareRun && !Restored.HasBoxFeed());
    const auto* Note=Restored.TrackNote();
    assert(bool(Note)==V.ShareRun);
    if (Note)
    {
        const auto Word=Before.Extra(86) ? "Рома прочитал":"на компьютере";
        assert(std::string_view(Note).find(Word)!=std::string_view::npos);
    }
    Undo(Restored,Before);
    // Загрузка прежнего числового решения поверх нового убирает отметку.
    assert(Restored.Decode(Old) && Restored.Encode()==Old && !Restored.SharedRun && !Restored.TrackNote());
    if (!V.AtStay())
    {
        R.SharedRun=true;
        assert(!R.HasSharedRun() && !R.TrackNote() && R.Encode()==Old);
    }
}

void Restart(Take V)
{
    assert(V.Arrive() && V.Now==P::Arrival && V.Pass && V.T==0. && !V.Pick);
    assert(!V.AtStay() && !V.ShareRun && !V.CanShare() && !V.Feed && V.RunCue()==46);
}

void Window(const Reading& B,Take Base,int Hz,Counts& C)
{
    const double Dt=1./Hz;
    assert(Base.Now==P::Order && Base.AtStay() && Base.T==0. && !Base.ShareRun);
    // В 30 Гц граница 2,55 с находится между кадрами. Дополнительно
    // подаём ввод точно на обеих границах и по обе стороны от них.
    for (double T:{.49999,.50,.50001,2.54999,2.55,2.55001})
    {
        auto V=Base;
        V.T=T;
        const bool Open=T>=.50 && T<=2.55;
        assert(V.CanShare()==Open);
        for (double Bad:{0.,-Dt,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
            assert(!V.Advance(Bad,0,true,false) && !V.ShareRun && V.T==T);
        V.Advance(Dt,0,true,false);
        assert(V.ShareRun==Open);
        Restart(V);
    }
    // Одно нажатие на каждом возможном кадре, бездействие и серия
    // нажатий с самого начала. Ранняя попытка не расходует окно.
    for (int Input=-2;Input<3*Hz;++Input)
    {
        auto V=Base;
        bool Accepted=false;
        const bool CheckReset=Input<0;
        for (int I=0;I<9*Hz;++I)
        {
            const bool Order=I<3*Hz;
            const bool Open=!Accepted && I*100>=50*Hz && I*100<=255*Hz;
            assert(V.Now==(Order ? P::Order:P::Departure) && V.ShareRun==Accepted && V.CanShare()==Open);
            assert(V.AtStay() && V.Pass && !V.AtStairs() && !V.AtBog() && !V.Loop() && !V.CanFeed());
            assert(V.Cue()==(Order ? 45:!Accepted ? 46:B.Extra(86) ? 48:47));
            assert(V.Duration()==(Order ? 3.:6.) && std::abs(V.StayTime()-I*Dt)<1.e-6);
            assert(V.Speak().Actor<0 && V.Pick==2 && !V.Decide(1,true,true));
            if (CheckReset) {Restart(V);++C.Resets;}
            const bool Hit=Input==-2 || I==Input || !Order;
            if (Hit && Open) Accepted=true;
            const bool Change=V.Advance(Dt,0,Hit,false);
            assert(Change==(I+1==3*Hz || I+1==9*Hz));
        }
        assert(V.Now==P::LastFrame && V.AtStay() && !V.AtStairs() && V.StayTime()==9.);
        assert(!V.Arrive() && !V.Advance(Dt,0,true,false) && V.ShareRun==Accepted);
        assert(Accepted==(Input==-2 || (Input*100>=50*Hz && Input*100<=255*Hz)));
        ++C.Trials;
        C.Accepted+=Accepted;
        Saved(B,V);
    }
}

void Routes(const Reading& B,bool Tower,int Hz,Counts& C)
{
    const double Dt=1./Hz;
    Take Base;
    Base.Begin(B);
    assert(Base.Known==B.Extra(86) && Base.AtTower()==Tower && Base.Arrive());
    for (int I=0;I<9*Hz;++I)
    {
        assert(Base.Now==P::Arrival && !Base.AtStay() && !Base.CanShare());
        Base.Advance(Dt,0,true,false);
    }
    if (Base.SwitchBack()) {Base.Pass=false;Base.Cut(P::Select);}
    assert(Base.Now==P::Select && !Base.ShareRun);
    for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
    {
        ++C.Routes;
        auto V=Base;
        assert(V.Decide(Pick,false,false) && !V.CanShare() && !V.Decide(0,true,false));
        V.Advance(Dt,0,true,false);
        assert(V.Decide(0,false,true) && V.Now==P::Select && !V.ShareRun && !V.Feed);
        assert(V.Decide(Pick,false,false));
        for (int I=0;I<2*Hz/5;++I) V.Advance(Dt,0,false,false);
        assert(V.Decide(0,true,false) && V.Now==P::Answer && !V.ShareRun);
        int Steps=0,Stairs=0;
        while (!V.AtStay() && V.Now!=P::LastFrame)
        {
            assert(++Steps<=30*Hz && !V.CanShare() && !V.ShareRun);
            Stairs+=V.AtStairs();
            if (V.T==0.) Restart(V);
            V.Advance(Dt,0,true,false);
        }
        assert(V.AtStay()==(Tower && Pick==2) && Stairs==(Tower ? 9*Hz:0));
        if (V.AtStay())
        {
            assert(Steps==15*Hz);
            Window(B,V,Hz,C);
        }
        else Saved(B,V);
    }
    // Буква c сама обозначает выбор 2. Не зависит от прежней цифры.
    // Для моста и разрыва дуэта синтетическая строка недопустима.
    Reading Loaded=B;
    if (Tower)
    {
        assert(Loaded.Decode(Finished(B,'c')) && Loaded.HasSharedRun() && Loaded.Choice[93]==2);
        assert(Loaded.Decode(Finished(B,'b')) && Loaded.HasBoxFeed() && !Loaded.SharedRun);
        assert(Loaded.Result()->Id==Ending::Bog && Loaded.Encode()==Finished(B,'b'));
        Undo(Loaded,B);
    }
    else
    {
        assert(!Loaded.Decode(Finished(B,'c')) && Loaded.Encode()==B.Encode() && !Loaded.SharedRun);
        ++C.Rejected;
    }
}
}

int main()
{
    std::puts("hz,plan,roma,routes,trials,accepted,local,roma_copy,restarts,rejected_c");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        Counts C;
        for (auto Bond:{Trust::InSync,Trust::Partners,Trust::Split})
            for (int CaptainPick:{1,2})
                Routes(Book(Plan,Bond,CaptainPick),CaptainPick==1 && Bond!=Trust::Split,Hz,C);
        const bool Roma=DeskReview::Path(Plan).Roma;
        assert(C.Routes==16 && C.Trials==2*(3*Hz+2) && C.Accepted==2*(255*Hz/100-Hz/2+2));
        assert(C.Resets==36*Hz && C.Rejected==4);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Roma,C.Routes,C.Trials,C.Accepted,
            Roma ? 0:C.Accepted,Roma ? C.Accepted:0,C.Resets,C.Rejected);
    }
}
