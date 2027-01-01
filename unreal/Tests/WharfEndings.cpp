// №83. Отвлечь Гошу и забрать диск недостаточно. Лишь решение
// доверить запись Утюгу в №84 меняет границу дружбы на развязке.
#include "PosadkaChapters.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaChapters;

Reading Before(bool Mark,int Cash,bool Gift,int Conflicts,bool Accuse,bool Hurt)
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
        assert(R.WharfSignal==End.WharfSignal && R.ScaleMark==End.ScaleMark && R.GiftBeat==End.GiftBeat);
        assert(R.Friendship()==End.Friendship() && R.History().GarageDollars==End.History().GarageDollars);
        assert(R.Choice==End.Choice && R.Answered==End.Answered);
        Bytes=std::max(Bytes,Saved.size());
        Seen|=1<<(int(R.Result()->Id)-1);
        while (R.Page>84) assert(R.Undo());
        assert(R.Encode()==Film && R.Friendship()==Initial);
        assert(R.Record(1,true) && R.Friendship()==Initial+(R.WharfSignal==2));
        assert(R.Undo() && R.Record(2,true) && R.Friendship()==Initial);
        assert(R.Undo() && R.Undo() && !R.WharfSignal && R.Encode()==Entry);
        ++Total;
    }
};
}

int main()
{
    std::puts("mark,choice83,signal,choice84,trust_added,garage_usd,split_boundary,sync_boundary,saves,ending_mask,max_bytes");
    int All=0;
    for (bool Mark:{false,true}) for (int Pick=1;Pick<=2+Mark;++Pick)
    for (int Signal:{0,1,2}) for (int Next:{1,2}) for (int Cash:{-1,0,1})
    {
        const bool Earn=Signal==2 && Next==1;
        Report Row;
        for (int Conflicts:{3,4,6,7}) for (bool Accuse:{false,true})
        for (bool Hurt:{false,true}) for (bool Gift:{false,true})
        {
            auto B=Before(Mark,Cash,Gift,Conflicts,Accuse,Hurt);
            const auto Entry=B.Encode();
            const int Initial=B.Friendship();
            if (!Mark) assert(!B.Record(3,true) && B.Encode()==Entry);
            assert(B.Record(Pick,true));
            B.WharfSignal=Signal;
            const auto Film=B.Encode();
            assert(Film.size()==Entry.size()+1 && Film[Film.size()-2]==(Signal==2 ? 'd':Signal ? 'a':'1')+Pick-1);
            assert(B.Friendship()==Initial && *B.Recall());
            if (!Mark) for (char Bad:{'3','c','f'})
            {
                auto Rejected=Film;Rejected[Rejected.size()-2]=Bad;
                Reading R;
                assert(!R.Decode(Rejected));
            }
            assert(B.Record(Next,true) && B.Friendship()==Initial+Earn && *B.Recall());
            while (B.Page<91) assert(B.Record(1,true));
            for (int Reply:{0,1,2}) for (int Captain:{1,2})
            {
                auto C=B;
                assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                C.Answered=Reply==1;
                assert(C.Record(Captain,true));
                const int Base=Initial+(Reply==2 ? 0:Reply==1 ? 3:2);
                assert(C.Friendship()==Base+Earn);
                const auto Past=C.History();
                assert(Past.Record==(Hurt ? Profile::Violent:Profile::Clean));
                assert(Past.GarageDollars==2'000'000+Cash*50'000);
                if (Captain==2 && Base==-3)
                {
                    assert(Past.Bond==(Earn ? Trust::Partners:Trust::Split));
                    assert(C.OptionsNow().Count()==(Earn ? 2:3));
                    ++Row.Split;
                }
                if (Captain==2 && Base==3)
                {
                    assert(Past.Bond==(Earn ? Trust::InSync:Trust::Partners));
                    auto Swim=C;
                    assert(Swim.Record(2,true) && Swim.Result());
                    assert(Swim.Result()->Id==(Hurt ? Ending::FailedSwim:
                        Earn && Cash>=0 ? Ending::TwoYearsLater:Ending::TakeBlame));
                    ++Row.Sync;
                }
                for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                {
                    auto End=C;
                    assert(End.Record(Last,true) && End.Result());
                    Row.ReadBack(End,Entry,Film,Initial);
                }
            }
        }
        assert(Row.Split && Row.Sync && Row.Total && Row.Seen==(Cash<0 ? 0x3bf:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu\n",Mark,Pick,Signal,Next,Earn,
            2'000'000+Cash*50'000,Row.Split,Row.Sync,Row.Total,Row.Seen,Row.Bytes);
        All+=Row.Total;
    }
    std::fprintf(stderr,"WharfEndings: %d saves restored, rewound and replayed at both thresholds\n",All);
}
