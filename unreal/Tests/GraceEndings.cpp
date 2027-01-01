// №85. Запись меняет доверие только через решение доверить Утюга Роме.
// Все старые пути спасения на воде остаются доступны при прежних условиях.
#include "WharfProfiles.h"

using namespace WharfProfiles;

namespace
{
bool Remembers(const Reading& B,std::string_view Key)
{
    return std::string_view(B.Recall()).find(Key)!=std::string_view::npos;
}

struct Results
{
    int Count=0,Mask=0,Calls=0,Denied=0,Sync=0,Split=0;
    size_t Bytes=0;
    void Restore(const Reading& End,const std::string& Before85,const std::string& Before86,int Initial)
    {
        const auto Saved=End.Encode();
        Reading R;
        assert(Saved.size()<=128 && R.Decode(Saved) && R.Encode()==Saved && R.Choice==End.Choice);
        assert(R.Result() && End.Result() && R.Result()->Id==End.Result()->Id);
        assert(R.Result()->MoneyForCar==End.Result()->MoneyForCar && R.Result()->Adapted==End.Result()->Adapted);
        assert(R.PortWitness==End.PortWitness && R.GraceTape==End.GraceTape && R.Answered==End.Answered);
        assert(R.Friendship()==End.Friendship() && R.History().GarageDollars==End.History().GarageDollars);
        Mask|=1<<(int(R.Result()->Id)-1);
        Bytes=std::max(Bytes,Saved.size());
        while (R.Page>87) assert(R.Undo());
        assert(!R.Answered && R.Friendship()==Initial+int(R.Extra(86)));
        assert(R.Undo() && R.Encode()==Before86 && R.Friendship()==Initial);
        assert(R.GraceTape==End.GraceTape && R.Record(1,true) && R.Friendship()==Initial);
        assert(R.Undo() && R.Undo() && !R.GraceTape && R.Encode()==Before85);
        assert(R.PortWitness==End.PortWitness && R.Undo() && !R.PortWitness);
        ++Count;
    }
};
}

int main()
{
    // В истории счёт меняется шагами по 50 тысяч. Отдельно проверяем
    // точное сравнение порога с шагом в доллар.
    for (int Dollar:{-1,0,1})
    {
        const Facts F{Trust::InSync,Profile::Clean,2'000'000+Dollar};
        const auto Swim=Resolve(Vitya::Shoot,Decision::Swim,F);
        assert(Swim && Swim->Id==(Dollar<0 ? Ending::TakeBlame:Ending::TwoYearsLater));
    }
    std::puts("witness,choice85,tape,choice86,trust_added,garage_usd,radio_rescues,blocked_rescues,split_boundary,sync_boundary,saves,ending_mask,max_bytes");
    int Total=0;
    for (bool Live:{false,true}) for (int Pick:{1,2}) for (bool Tape:{false,true})
    for (int Key=1;Key<=2+int(Tape);++Key) for (int Cash:{-1,0,1})
    {
        const bool Earn=Key==3;
        Results Row;
        for (int Conflicts:{3,4,6,7}) for (bool Accuse:{false,true})
        for (bool Hurt:{false,true}) for (bool Gift:{false,true}) for (int Batya:{1,2})
        {
            auto B=Before(Gift,Cash,Gift,Conflicts,Accuse,Hurt);
            assert(B.Record(Gift ? 3:2,true));
            B.WharfSignal=Gift ? 2:1;
            assert(B.Record(Batya,true));
            B.PortWitness=Live;
            const auto Entry=B.Encode();
            const int Initial=B.Friendship();
            assert(B.Page==85 && !B.GraceTape && B.Record(Pick,true));
            B.GraceTape=Tape;
            const auto Stop=B.Encode();
            assert(Stop.size()==Entry.size()+1 && Stop[Stop.size()-2]==(Tape ? 'a':'1')+Pick-1);
            assert(B.Friendship()==Initial && B.Page==86 && B.OptionsNow().Count()==2+int(Tape));
            assert(Remembers(B,"Ром")==Tape && Remembers(B,Pick==1 ? "Царёв":"склейк"));
            Reading Check;
            assert(Check.Decode(Stop) && Check.Encode()==Stop && Check.GraceTape==Tape);
            if (!Tape) assert(!B.Record(3,true) && B.Encode()==Stop);
            assert(B.Record(Key,true) && B.Friendship()==Initial+Earn);
            assert(B.Page==87 && Remembers(B,"вернуться")==Earn && Remembers(B,"под башней")==(Key==2));
            if (Earn)
            {
                auto Broken=B.Encode();
                Broken[Stop.size()-2]=char('0'+Pick);
                assert(!Check.Decode(Broken));
            }
            for (int Dog:{1,2}) for (int Crew:{1,2})
            {
                auto R=B;
                assert(R.Record(Dog,true) && R.Record(Crew,true) && R.Page==89);
                const bool Need=Dog==2 && Crew==2,Can=!Need || Live;
                assert(R.OptionsNow().Count()==(Can ? 3:2) && Remembers(R,"катер")==(Need && Live));
                const auto Prior=R.Encode();
                if (!Can)
                {
                    assert(!R.Record(3,true) && R.Encode()==Prior);
                    ++Row.Denied;
                }
                if (Need && Live) ++Row.Calls;
                for (int Way=1;Way<=R.OptionsNow().Count();++Way)
                {
                    assert(R.Record(Way,true) && *R.Recall());
                    assert(R.Undo() && R.Encode()==Prior);
                }
                assert(R.Record(Can ? 3:1,true));
                for (int Tell:{1,2}) for (int Reply:{0,1,2}) for (int Captain:{1,2})
                {
                    auto C=R;
                    assert(C.Record(Tell,true) && C.Page==91 && Remembers(C,"Рома")==Earn);
                    assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                    C.Answered=Reply==1;
                    assert(C.Record(Captain,true));
                    const int Base=Initial+(Tell==1 ? 1:-1)+(Reply==2 ? -1:Reply==1 ? 2:1);
                    assert(C.Friendship()==Base+Earn && C.History().GarageDollars==2'000'000+Cash*50'000);
                    if (Captain==2 && Base==-3)
                    {
                        assert(C.History().Bond==(Earn ? Trust::Partners:Trust::Split));
                        assert(C.OptionsNow().Count()==(Earn ? 2:3));
                        ++Row.Split;
                    }
                    if (Captain==2 && Base==3)
                    {
                        assert(C.History().Bond==(Earn ? Trust::InSync:Trust::Partners));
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
                        Row.Restore(End,Entry,Stop,Initial);
                    }
                }
            }
        }
        assert(Row.Calls==(Live ? 64:0) && Row.Denied==(Live ? 0:64));
        assert(Row.Split && Row.Sync && Row.Count && Row.Mask==(Cash<0 ? 0x3bf:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu\n",Live,Pick,Tape,Key,Earn,
             2'000'000+Cash*50'000,Row.Calls,Row.Denied,Row.Split,Row.Sync,Row.Count,Row.Mask,Row.Bytes);
        Total+=Row.Count;
    }
    std::fprintf(stderr,"GraceEndings: %d saves restored, rewound and replayed across both trust thresholds\n",Total);
}
