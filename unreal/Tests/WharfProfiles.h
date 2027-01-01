// №83–84. Один и тот же профиль до визита и откат после развязки.
#pragma once
#include "PosadkaChapters.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string_view>

namespace WharfProfiles
{
using namespace PosadkaChapters;

inline Reading Before(bool Mark,int Cash,bool Gift,int Conflicts,bool Accuse,bool Hurt)
{
    Reading B;
    constexpr int Quarrel[]={4,12,22,24,45,49,66};
    for (int I=0;I<83;++I)
    {
        const bool Argue=std::find(Quarrel,Quarrel+Conflicts,I)!=Quarrel+Conflicts;
        // Доля после банка и аренды, с поправками за сумку и перенос показа.
        const bool Pay=I==61 || (Cash<0 && (I==36 || I==56)) || (I==69 && Cash<=0);
        const bool Second=Argue || Pay || (I==26 && Hurt) || (I==50 && Accuse) || I==77;
        assert(B.Record(I==82 ? 1+Conflicts%3:I==79 ? 3:Second ? 2:1,true));
        if (I==39) B.ScaleMark=Mark;
        if (I==77) B.LotTape=true;
        if (I==78) B.RailMark=true;
        if (I==81) B.Road81=2;
    }
    B.GiftBeat=Gift;
    assert(B.History().GarageDollars==2'000'000+Cash*50'000);
    assert(B.Friendship()==8-2*Conflicts-Accuse+Gift);
    assert(B.OptionsNow().Count()==2+Mark && !B.WharfSignal && B.CanReply());
    return B;
}

struct Report
{
    int Total=0,Seen=0,Split=0,Sync=0;
    std::size_t Bytes=0;
    void ReadBack(const Reading& End,const std::string& Entry,const std::string& Film,int Initial)
    {
        const auto Saved=End.Encode();
        Reading R;
        assert(Saved.size()<=128 && R.Decode(Saved) && R.Encode()==Saved);
        assert(R.Result() && End.Result() && R.Result()->Id==End.Result()->Id);
        assert(R.Result()->MoneyForCar==End.Result()->MoneyForCar && R.Result()->Adapted==End.Result()->Adapted);
        assert(R.PortWitness==End.PortWitness && R.WharfSignal==End.WharfSignal && R.ScaleMark==End.ScaleMark && R.GiftBeat==End.GiftBeat);
        assert(R.Friendship()==End.Friendship() && R.History().GarageDollars==End.History().GarageDollars);
        assert(R.Choice==End.Choice && R.Answered==End.Answered);
        Bytes=std::max(Bytes,Saved.size());
        Seen|=1<<(int(R.Result()->Id)-1);
        while (R.Page>84) assert(R.Undo());
        assert(!R.PortWitness && R.Encode()==Film && R.Friendship()==Initial);
        assert(R.Record(1,true) && R.Friendship()==Initial+(R.WharfSignal==2));
        assert(R.Undo() && R.Record(2,true) && R.Friendship()==Initial);
        assert(R.Undo() && R.Undo() && !R.WharfSignal && R.Encode()==Entry);
        ++Total;
    }
};
}
