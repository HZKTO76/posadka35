// №60. Один и тот же путь к мосту с ответом напарника и без него.
// Две разные границы доверия, размер прежнего журнала не меняется.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace PosadkaChapters;

static void Legacy()
{
    const auto Choices0=std::string("111133133113211111211112133233332")+std::string(61,'1')+".";
    for (char Family:std::string_view("CA")) for (const auto* Version:{"1/","2/1/","3/0E/"})
    {
        auto Prefix=std::string("P35")+Family+Version;
        if (*Version=='3') Prefix="R/K/E30/B29/L20/D28/S26/"+Prefix;
        for (int Room:{1,2})
        {
            auto Old=Prefix+(*Version=='3' ? Choices0:std::string(94,'1')+".");
            if (*Version=='3') assert(Old.size()==128);
            const auto Slot=Prefix.size()+60;
            Old[Slot]=char('0'+Room);
            Reading B;
            assert(B.Decode(Old) && B.Encode()==Old && !B.SuiteKnock && B.Result());
            auto Live=Old;Live[Slot]=char('V'+Room-1);
            Reading Restored;
            assert(Restored.Decode(Live) && Restored.Encode()==Live && Restored.SuiteKnock);
            assert(Restored.Choice[60]==Room && Restored.Friendship()==B.Friendship()+1);
            assert(Restored.History().GarageDollars==B.History().GarageDollars);
            assert(Restored.Result());
            for (int I=0;I<94;++I)
                if (I!=60)
                {
                    auto Wrong=Old;Wrong[Prefix.size()+I]=Live[Slot];
                    assert(!Restored.Decode(Wrong) && Restored.Encode()==Live);
                }
            while (Restored.Page>61) assert(Restored.Undo() && Restored.SuiteKnock);
            assert(Restored.Undo() && !Restored.SuiteKnock && Restored.Page==60);
            assert(Restored.Record(Room,true) && Restored.Encode()==Old.substr(0,Slot+1)+".");
        }
    }
}

int main()
{
    Legacy();
    std::puts("room,trust_without_reply,reply,trust_at_bridge,violent,fund_usd,ending");
    for (int Room:{1,2}) for (int Base:{-3,3}) for (bool Reply:{false,true})
    for (bool Hurt:{false,true}) for (bool Club:{false,true})
    {
        Reading B;
        // К №60 четыре либо одна из шести проверок друзей пройдены.
        // На №50 публичная ссора отнимает балл, затем три примирения и ещё одна ссора.
        while (B.Page<93)
        {
            const int I=B.Page;
            const bool No=I==45 || I==49 || (Base<0 && (I==12 || I==22 || I==24)) ||
                I==50 || I==91 || I==92 || (Hurt && I==26) || (Club && I==59);
            assert(B.Record(I==60 ? Room:No ? 2:1,true));
            if (I==60)
            {
                B.SuiteKnock=Reply;
                assert(B.Decode(B.Encode()) && B.SuiteKnock==Reply);
                assert(B.Friendship()==Base-2+Reply);
            }
        }
        const auto F=B.History();
        assert(B.Friendship()==Base+Reply && (F.Record==Profile::Violent)==Hurt);
        assert((F.GarageDollars>=GarageTarget)==!Club);
        const bool Apart=Base==-3 && !Reply;
        assert(F.Bond==(Apart ? Trust::Split:Base==3 && Reply ? Trust::InSync:Trust::Partners));
        assert(Choices(B.Captain(),F.Bond)[1]==(Apart ? Decision::CoverUtyug:Decision::Swim));
        assert(B.Record(2,true) && B.Decode(B.Encode()) && B.Result());
        const auto Id=B.Result()->Id;
        assert(Id==(Apart ? Ending::CoverUtyug:Hurt ? Ending::FailedSwim:
            !Club && Base==3 && Reply ? Ending::TwoYearsLater:Ending::TakeBlame));
        std::printf("%d,%d,%d,%d,%d,%lld,%d\n",Room,Base,int(Reply),B.Friendship(),int(Hurt),
            static_cast<long long>(F.GarageDollars),int(Id));
    }
}
