// №83. Отвлечь Гошу и забрать диск недостаточно. Лишь решение
// доверить запись Утюгу в №84 меняет границу дружбы на развязке.
#include "WharfProfiles.h"

using namespace WharfProfiles;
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
