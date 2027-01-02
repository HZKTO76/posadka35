// Проверка последствий №70–73 через оба окна реакции до развязки.
#pragma once
#include "PosadkaChapters.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace FlightCheck
{
using PosadkaChapters::Reading;
using PosadkaChapters::Rehearsal;
inline Reading Reload(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S) && R.Encode()==S && R.Choice==B.Choice);
    assert(B.LastCall==R.LastCall && B.TowStrap==R.TowStrap && B.RadioMark==R.RadioMark && B.ShowNotice==R.ShowNotice && B.FlightStub==R.FlightStub);
    return R;
}
struct Totals
{
    int Books=0,Shows=0,Fees=0,Early72=0,Calls=0,Early74=0,Trials=0,Finals=0;
    std::array<unsigned,10> Result{};
    bool operator==(const Totals&) const=default;
};

// Пробуем нажать на каждом кадре, включая последний показанный. Одновременно
// доводим второй прогон до тайм-аута. Оба исхода идут дальше по сценарию.
inline std::array<Reading,2> Beat(const Reading& B,int Hz,double Start,int& Early)
{
    assert(B.BeatTest());
    const double Dt=1./Hz;
    Rehearsal R;
    R.Open=true;
    R.Book=Reload(B);
    const auto Next=[&](Rehearsal& P,bool Hit)
    {
        return P.Step(Dt,true,false,false,false,Hit,0,true,true);
    };
    assert(!R.Step(Dt,true,false,false,true,false,0,true,true));
    assert(R.Running() && !R.Window());
    Reading Success;
    for (int Frame=1;R.Running();++Frame)
    {
        const bool Hit=double(Frame-1)/Hz>=Start-1.e-6;
        const bool Last=double(Frame)/Hz>=1.45-1.e-6;
        auto Press=R;
        assert(Frame<=2*Hz && Next(Press,true)==Hit);
        if (Hit)
        {
            assert(Press.Book.Page==B.Page+1 && Press.Book.First(B.Page));
            Success=Press.Book;
        }
        if (Frame-1==Hz/2 && Hit) ++Early;
        assert(Next(R,false)==Last);
        assert(R.Window()==(double(Frame)/Hz>=Start-1.e-6 && !Last));
        if (Frame==Hz)
        {
            auto Cancel=R;
            assert(!Cancel.Step(Dt,true,false,true,false,false,0,true,true));
            assert(!Cancel.Running() && Cancel.Book.Encode()==B.Encode());
            assert(!Cancel.Step(Dt,true,true,false,false,false,0,true,true));
            assert(!Cancel.Open && Cancel.Book.Encode()==B.Encode());
        }
    }
    assert(R.Book.Page==B.Page+1 && R.Book.Choice[B.Page]==2);
    auto Timeout=Reload(R.Book);
    assert(R.Book.Undo() && R.Book.Encode()==B.Encode());
    return {Reload(Success),Timeout};
}

inline void Finish(Reading B,bool Discord,Totals& C)
{
    assert(B.Page==75 || (B.Page==76 && B.Choice[75]==2) || B.Page==77);
    while (B.Page<92)
    {
        const bool Dispute=B.Page==76 || B.Page==90 || B.Page==91;
        assert(B.Record(Discord && Dispute ? 2:1,true));
    }
    for (int Deal:{1,2})
    {
        auto Route=B;
        assert(Route.Record(Deal,true));
        for (int I=1;I<=Route.OptionsNow().Count();++I)
        {
            auto Final=Route;
            assert(Final.Record(I,true) && Final.Finished());
            auto End=Reload(Final).Result();
            assert(End && int(End->Id)>=1 && int(End->Id)<=10);
            ++C.Result[int(End->Id)-1];
            ++C.Finals;
        }
    }
    ++C.Trials;
}
}
