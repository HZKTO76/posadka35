// №93 «Сторона Б». Решение Утюга, отмена, подписи из №48 и старые профили.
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

Reading Book(int Plan,Trust Bond,int CaptainPick,bool Duo)
{
    auto B=DeskReview::Book(Plan);
    B.BothNamed=Duo;
    B.CoinTake=Plan%2==0;
    B.Choice[48]=B.CoinTake ? 2:1;
    assert(B.Record(DeskReview::Choice(Plan),true));
    B.Answered=DeskReview::Path(Plan).Matched;
    assert(B.Record(CaptainPick,false) && B.Page==93);
    for (int I:{4,12,22,24,45,49,66,76})
    {
        if (B.History().Bond==Bond) break;
        B.Choice[I]=2;
    }
    assert(B.History().Bond==Bond && !B.TapeCopy && !B.HasTapeCopy() && !B.TrackNote());
    Reading R;
    assert(R.Decode(B.Encode()) && R.Encode()==B.Encode() && R.BothNamed==Duo);
    return R;
}

std::string Finished(const Reading& B,char Choice)
{
    auto S=B.Encode();
    S.insert(S.size()-1,1,Choice);
    return S;
}

void Saved(const Reading& Before,const Take& V)
{
    auto R=Before;
    assert(V.Now==P::LastFrame && R.Record(V.Pick,false) && R.Result());
    const auto Old=Finished(Before,char('0'+V.Pick));
    assert(R.Encode()==Old && !R.TrackNote());
    const auto Id=R.Result()->Id;
    assert((Id==Ending::Defend)==V.AtTape());
    R.TapeCopy=V.AtTape() && V.CopyTape;
    const auto Line=V.CopyTape ? Finished(Before,'d'):Old;
    assert(R.HasTapeCopy()==V.CopyTape && R.Encode()==Line);
    Reading Loaded;
    assert(Loaded.Decode(Line) && Loaded.Encode()==Line && Loaded.Result()->Id==Id);
    assert(Loaded.TapeCopy==V.CopyTape && Loaded.HasTapeCopy()==V.CopyTape);
    assert(!Loaded.HasBoxFeed() && !Loaded.HasSharedRun() && Loaded.BothNamed==V.DuoCredit);
    const auto* Note=Loaded.TrackNote();
    assert(bool(Note)==V.CopyTape);
    if (Note)
    {
        const auto Text=std::string_view(Note);
        assert(Text.find("«Сторона Б»")!=Text.npos && Text.find("Царёв")!=Text.npos);
        assert((Text.find("Утюг")!=Text.npos)==V.DuoCredit);
        assert(Text.find(V.DuoCredit ? "две подписи":"одна подпись")!=Text.npos);
    }
    if (!V.AtTape())
    {
        R.TapeCopy=true;
        assert(!R.HasTapeCopy() && !R.TrackNote() && R.Encode()==Old);
    }
    // Откат оставляет имена на исходной записи. Обычный выбор из
    // журнала не включает выпуск, даже если перед этим он был разрешён.
    auto Back=Loaded;
    assert(Back.Undo() && !Back.TapeCopy && !Back.TrackNote() && Back.Encode()==Before.Encode());
    assert(Back.Record(V.Pick,false) && Back.Encode()==Old);
    assert(Loaded.Decode(Old) && Loaded.Encode()==Old && !Loaded.TapeCopy && !Loaded.TrackNote());
    if (V.CopyTape)
    {
        for (char Mark:{'b','c'})
        {
            assert(Loaded.Decode(Line) && Loaded.Decode(Finished(Before,Mark)));
            assert(!Loaded.TapeCopy && Loaded.HasBoxFeed()==(Mark=='b') && Loaded.HasSharedRun()==(Mark=='c'));
        }
        assert(Loaded.Decode(Line) && Loaded.Decode(Before.Encode()) && !Loaded.TapeCopy);
    }
}

void Restart(Take V)
{
    const bool Duo=V.DuoCredit;
    assert(V.Arrive() && V.Now==P::Arrival && V.Pass && !V.Pick && !V.CanCopy());
    assert(V.DuoCredit==Duo && !V.AtTape() && !V.CopyTape && !V.ShareRun && !V.Feed && V.TapeCue()==49);
}

void Run(Take V,const Reading& B,int Pick,bool Tape,bool Copy,int Hz)
{
    const double Dt=1./Hz;
    assert(V.Decide(Pick,false,false) && V.CanCopy()==Tape && !V.CopyTape);
    for (double Bad:{0.,-Dt,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        assert(!V.Advance(Bad,0,true,false) && !V.CopyTape && V.T==0.);
    // Переключаем дважды и снова включаем. До 400 мс Enter закрыт.
    for (int I=0;I<3;++I)
    {
        V.Advance(Dt,0,true,false);
        assert(V.CopyTape==(Tape && I!=1) && !V.Decide(0,true,false));
    }
    Restart(V);
    assert(V.Decide(0,false,true) && V.Now==P::Select && !V.CopyTape && !V.Pick && !V.Feed);
    assert(V.Decide(Pick,false,false) && !V.CopyTape);
    // Разрешение должно пережить повтор звукового блока подтверждения.
    for (int I=0;I<3*Hz;++I)
    {
        assert(V.Now==P::Confirm && V.CanAgree()==(I>=2*Hz/5) && V.CanCopy()==Tape);
        V.Advance(Dt,0,I==0 && Copy,false);
        assert(V.CopyTape==Copy && V.Cue()<49);
    }
    assert(V.Decide(0,true,false) && V.Now==P::Answer && !V.CanCopy());
    const int Cue=!Copy ? 49:B.BothNamed ? 51:50;
    int Frames=0,Stairs=0,Seen=0;
    while (V.Now!=P::LastFrame)
    {
        assert(Frames<30*Hz && !V.CanCopy() && V.CopyTape==Copy && V.Pick==Pick);
        assert(V.AtStairs()==(V.Now==P::Stairs) && V.AtTape()==(V.Now==P::Tape));
        assert(V.TapeCue()==Cue && !B.TapeCopy && !B.Result());
        if (V.AtStairs()) {assert(V.Cue()==23+Pick);++Stairs;}
        if (V.AtTape())
        {
            assert(Tape && V.Pass && !V.Loop() && V.Duration()==6. && V.Speak().Actor<0);
            assert(!V.AtStay() && !V.AtBog() && !V.AtStairs() && !V.CanFeed() && !V.CanShare());
            assert(Frames==15*Hz+Seen && std::abs(V.TapeTime()-Seen*Dt)<1.e-6);
            assert(V.Cue()==Cue && !V.Decide(1,true,true));
            Restart(V);
            ++Seen;
        }
        else assert(V.AtLegacy() ? V.Cue()==52:V.Cue()<49);
        if (V.T==0.) Restart(V);
        V.Advance(Dt,0,true,false);
        ++Frames;
    }
    assert(Stairs==(V.AtTower() ? 9*Hz:0) && Seen==(Tape ? 6*Hz:0) && V.AtTape()==Tape);
    assert(!V.AtStairs() && !V.CanCopy() && !V.Cue() && !V.Arrive() && !V.Advance(Dt,0,true,false));
    if (Tape) assert(V.TapeTime()==6. && V.TapeCue()==Cue && Frames==21*Hz);
    Saved(B,V);
}
}

int main()
{
    std::puts("hz,plan,routes,local,solo,duo,rejected_d");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        int Routes=0,Local=0,Solo=0,Pair=0,Rejected=0;
        for (bool Duo:{false,true}) for (auto Bond:{Trust::InSync,Trust::Partners,Trust::Split})
            for (int CaptainPick:{1,2})
            {
                const auto B=Book(Plan,Bond,CaptainPick,Duo);
                const bool Tower=CaptainPick==1 && Bond!=Trust::Split;
                Take V;
                V.Begin(B);
                assert(V.AtTower()==Tower && V.DuoCredit==Duo && V.Arrive());
                for (int I=0;I<9*Hz;++I)
                {
                    assert(V.Now==P::Arrival && !V.CanCopy() && !V.CopyTape);
                    V.Advance(1./Hz,0,true,false);
                }
                if (V.SwitchBack()) {V.Pass=false;V.Cut(P::Select);}
                assert(V.Now==P::Select && !V.CanCopy() && !V.CopyTape);
                for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
                {
                    const bool Tape=Tower && Pick==3;
                    Run(V,B,Pick,Tape,false,Hz);
                    ++Routes;
                    if (!Tape) continue;
                    ++Local;
                    Run(V,B,Pick,true,true,Hz);
                    ++Routes;
                    if (Duo) ++Pair;
                    else ++Solo;
                }
                if (!Tower)
                {
                    auto Invalid=B;
                    assert(!Invalid.Decode(Finished(B,'d')) && Invalid.Encode()==B.Encode() && !Invalid.TapeCopy);
                    ++Rejected;
                }
            }
        assert(Routes==36 && Local==4 && Solo==2 && Pair==2 && Rejected==8);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Routes,Local,Solo,Pair,Rejected);
    }
}
