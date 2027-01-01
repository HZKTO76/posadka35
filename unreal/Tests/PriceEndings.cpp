// №84. Кто услышал обещание Гоши и можно ли позвать катер в №89.
#include "WharfProfiles.h"

using namespace WharfProfiles;
int main()
{
    std::puts("signal,choice84,witness,garage_usd,radio_rescues,blocked_rescues,saves,ending_mask,max_bytes");
    int Total=0;
    for (int Signal:{0,1,2}) for (int Pick:{1,2}) for (bool Live:{false,true})
    for (int Cash:{-1,0,1})
    {
        Report Row;
        int Calls=0,Denied=0;
        for (int Conflicts:{3,4,6,7}) for (bool Accuse:{false,true})
        for (bool Hurt:{false,true}) for (bool Gift:{false,true})
        {
            auto B=Before(Gift,Cash,Gift,Conflicts,Accuse,Hurt);
            const auto Entry=B.Encode();
            const int Initial=B.Friendship();
            assert(B.Record(Gift ? 3:2,true));
            B.WharfSignal=Signal;
            const auto Film=B.Encode();
            assert(B.Record(Pick,true));
            B.PortWitness=Live;
            const auto Slot=B.Encode();
            assert(Slot[Slot.size()-2]==(Live ? 'a':'1')+Pick-1);
            const int Bond=Initial+(Signal==2 && Pick==1);
            assert(B.Friendship()==Bond && (std::string_view(B.Recall()).find("причал")!=std::string_view::npos)==Live);
            assert(B.Record(1,true) && B.Record(1,true));
            for (int Dog:{1,2}) for (int Crew:{1,2})
            {
                auto R=B;
                assert(R.Record(Dog,true) && R.Record(Crew,true));
                const bool Need=Dog==2 && Crew==2;
                const bool Can=!Need || Live;
                const auto Prior=R.Encode();
                assert(R.Page==89 && R.OptionsNow().Count()==(Can ? 3:2));
                assert((std::string_view(R.Recall()).find("катер")!=std::string_view::npos)==(Need && Live));
                if (!Can)
                {
                    assert(!R.Record(3,true) && R.Encode()==Prior);
                    ++Denied;
                }
                assert(R.Record(Can ? 3:1,true));
                if (Need && Live)
                {
                    ++Calls;
                    assert(*R.Recall() && R.Extra(89));
                    auto Broken=R.Encode();
                    Broken[Slot.size()-2]=char('0'+Pick); // Стереть свидетеля задним числом нельзя.
                    Reading Check;
                    assert(!Check.Decode(Broken));
                }
                assert(R.Undo() && R.Encode()==Prior);
                assert(R.Record(Can ? 3:2,true) && R.Record(1,true));
                for (int Reply:{0,1,2}) for (int Captain:{1,2})
                {
                    auto C=R;
                    assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                    C.Answered=Reply==1;
                    assert(C.Record(Captain,true));
                    assert(C.Friendship()==Bond+(Reply==2 ? 0:Reply==1 ? 3:2));
                    for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                    {
                        auto End=C;
                        assert(End.Record(Last,true) && End.Result());
                        Row.ReadBack(End,Entry,Film,Initial);
                    }
                }
            }
        }
        assert(Calls==(Live ? 32:0) && Denied==(Live ? 0:32));
        assert(Row.Total && Row.Seen==(Cash<0 ? 0x3bf:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%zu\n",Signal,Pick,Live,2'000'000+Cash*50'000,
                    Calls,Denied,Row.Total,Row.Seen,Row.Bytes);
        Total+=Row.Total;
    }
    std::fprintf(stderr,"PriceEndings: %d saves restored and rewound across the chapter boundary\n",Total);
}
