// №82. Один обнаруженный повтор может вывести друзей из ссоры или
// довести доверие до «Спелись». Судьбу денег и поступков он не меняет.
#include "PosadkaChapters.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaChapters;

// 1,95 / 2 / 2,05 млн после расходов. Все три суммы получаем по ходу
// истории, в том числе через потерю сумки в №56 или аренду ДК в №70.
Reading Arrive(bool Tape,bool Sample,int Cash,int Disputes,bool Accuse,bool Hurt,int Road)
{
    Reading B;
    constexpr int Conflict[]={4,12,22,24,45,49,66};
    for (int I=0;I<82;++I)
    {
        const bool Argue=std::find(Conflict,Conflict+Disputes,I)!=Conflict+Disputes;
        const bool Cost=(Cash<0 && (I==36 || I==56)) || I==61 || (I==69 && Cash<=0);
        const bool Second=Argue || Cost || (Hurt && I==26) || (Accuse && I==50) || (Tape && I==77);
        assert(B.Record(I==81 ? Road:(Sample && I==65) || I==79 ? 3:Second ? 2:1,true));
        if (I==64 && Sample) B.CinemaCopy=3;
        if (I==76) B.KeyEcho=true;
        if (I==77) B.LotTape=Tape;
        if (I==78) B.RailMark=true;
        if (I==80) B.ExitOrder=true;
    }
    B.Road81=Road==1 ? 1:Road==2 ? 3:5;
    assert(B.OptionsNow().Count()==2+Tape && !B.GiftBeat && B.CanReply());
    assert(B.History().GarageDollars==2'000'000+50'000*Cash);
    assert(B.Friendship()==8-2*Disputes+Sample-Accuse);
    return B;
}

Trust Bond(int Score)
{
    return Score>=4 ? Trust::InSync:Score<=-3 ? Trust::Split:Trust::Partners;
}
}

int main()
{
    int Total=0;
    std::puts("tape,sample,choice,matched,garage_usd,split_to_partners,partners_to_sync,saves,ending_mask,max_bytes");
    for (bool Tape:{false,true}) for (bool Sample:{false,true})
    for (int Pick=1;Pick<=2+Tape;++Pick) for (bool Matched:{false,true})
    for (int Cash:{-1,0,1})
    {
        int Seen=0,Saves=0,Split=0,Sync=0;
        std::size_t Bytes=0;
        for (int Disputes:{3,4,6,7}) for (bool Accuse:{false,true})
        for (bool Hurt:{false,true}) for (int Road:{1,2,3})
        {
            auto B=Arrive(Tape,Sample,Cash,Disputes,Accuse,Hurt,Road);
            const auto Arrival=B.Encode();
            const int Initial=B.Friendship();
            if (!Tape) assert(!B.Record(3,true) && B.Encode()==Arrival);
            assert(B.Record(Pick,true));
            const auto Legacy=B.Encode();
            B.GiftBeat=Matched;
            const auto Film=B.Encode();
            assert(Film.size()==Legacy.size() && Film[Film.size()-2]==(Matched ? 'a':'1')+Pick-1);
            assert(B.Friendship()==Initial+Matched && *B.Recall());
            if (!Tape)
            {
                Reading Check;
                auto Invalid=Film;
                Invalid[Invalid.size()-2]='c';
                assert(!Check.Decode(Invalid));
            }
            while (B.Page<91) assert(B.Record(1,true));
            for (int Reply:{0,1,2}) for (int Captain:{1,2})
            {
                auto C=B;
                assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                C.Answered=Reply==1;
                assert(C.Record(Captain,true));
                const int Base=Initial+(Reply==2 ? 0:Reply==1 ? 3:2);
                auto Miss=C;Miss.GiftBeat=false;
                auto Hit=C;Hit.GiftBeat=true;
                assert(Miss.Friendship()==Base && Hit.Friendship()==Base+1);
                assert(Miss.History().Bond==Bond(Base) && Hit.History().Bond==Bond(Base+1));
                assert(Miss.History().GarageDollars==Hit.History().GarageDollars);
                assert(Miss.History().Record==Hit.History().Record);
                // На мосту при -3 исчезает третья кнопка. При +3 меняется
                // исход попытки уплыть, если общак цел и не было жестокости.
                if (Captain==2 && Base==-3)
                {
                    assert(Miss.OptionsNow().Count()==3 && Hit.OptionsNow().Count()==2);
                    assert(!Hit.Record(3,true));
                    ++Split;
                }
                if (Captain==2 && Base==3)
                {
                    assert(Miss.Record(2,true) && Hit.Record(2,true) && Miss.Result() && Hit.Result());
                    assert(Miss.Result()->Id==(Hurt ? Ending::FailedSwim:Ending::TakeBlame));
                    assert(Hit.Result()->Id==(Hurt ? Ending::FailedSwim:
                        Cash<0 ? Ending::TakeBlame:Ending::TwoYearsLater));
                    ++Sync;
                }
                for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                {
                    auto End=C;
                    assert(End.Record(Last,true) && End.Result());
                    const auto Saved=End.Encode();
                    Reading Check;
                    assert(Saved.size()<=128 && Check.Decode(Saved) && Check.Encode()==Saved);
                    assert(Check.LotTape==Tape && Check.Extra(65)==Sample && Check.Road81==B.Road81);
                    assert(Check.GiftBeat==Matched && Check.Choice[82]==Pick && Check.Answered==(Reply==1));
                    assert(Check.Friendship()==Base+Matched && Check.History().Bond==Bond(Base+Matched));
                    assert(Check.History().GarageDollars==2'000'000+50'000*Cash);
                    assert(Check.History().Record==(Hurt ? Profile::Violent:Profile::Clean));
                    assert(Check.Result() && Check.Result()->Id==End.Result()->Id);
                    assert(Check.Result()->MoneyForCar==End.Result()->MoneyForCar);
                    Seen|=1<<(int(Check.Result()->Id)-1);
                    Bytes=std::max(Bytes,Saved.size());
                    while (Check.Page>83) assert(Check.Undo());
                    assert(Check.Encode()==Film && Check.Friendship()==Initial+Matched);
                    assert(Check.Undo() && !Check.GiftBeat && Check.Encode()==Arrival);
                    assert(Check.Friendship()==Initial && Check.Record(Pick,true) && Check.Encode()==Legacy);
                    ++Saves;
                }
            }
        }
        assert(Split && Sync && Saves && Seen==(Cash<0 ? 0x3bf:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu\n",Tape,Sample,Pick,Matched,
            2'000'000+50'000*Cash,Split,Sync,Saves,Seen,Bytes);
        Total+=Saves;
    }
    std::fprintf(stderr,"GiftEndings: %d saves restored and rewound, -3/-2 and 3/4, 7 + 3 outcomes\n",Total);
}
