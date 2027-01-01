// №86. Два независимых последствия. Предупреждение Ромы даёт доверие один раз,
// свисток меняет доступные действия с Рокко. Остальные спасения остаются в силе.
#include "WharfProfiles.h"

using namespace WharfProfiles;

namespace
{
bool Says(const Reading& B,std::string_view Text)
{
    return std::string_view(B.Recall()).find(Text)!=std::string_view::npos;
}

struct Stats
{
    int Saves=0,Mask=0,Whistle=0,Radio=0,Denied=0;
    std::size_t Max=0;

    void Check(const Reading& End,const Reading& Roof,const Reading& Dog)
    {
        const auto Save=End.Encode();
        Reading R;
        assert(Save.size()<=128 && R.Decode(Save) && R.Choice==End.Choice && R.Encode()==Save);
        assert(R.GraceTape==Roof.GraceTape && R.RoofSignal==Dog.RoofSignal && R.PortWitness==End.PortWitness);
        assert(R.Friendship()==End.Friendship() && R.History().GarageDollars==End.History().GarageDollars);
        assert(R.Result() && End.Result() && R.Result()->Id==End.Result()->Id);
        assert(R.Result()->MoneyForCar==End.Result()->MoneyForCar && R.Result()->Adapted==End.Result()->Adapted);
        assert(!Provisional(R.Result()->Id) || R.Result()->Adapted);
        Mask|=1<<(int(R.Result()->Id)-1);
        Max=std::max(Max,Save.size());
        // Возврат с развязки до показа сохраняет команду. Переигровка крыши
        // без фиксатора закрывает третий ответ с псом и сохраняет находку в №85.
        while (R.Page>87) assert(R.Undo());
        assert(R.Encode()==Dog.Encode() && R.RoofSignal==Dog.RoofSignal && R.Friendship()==Dog.Friendship());
        assert(R.Undo() && R.Encode()==Roof.Encode() && !R.RoofSignal && R.Friendship()==Roof.Friendship());
        assert(R.Record(Dog.Choice[86],true) && !R.Record(3,true));
        assert(R.OptionsNow().Count()==2 && R.Friendship()==Dog.Friendship());
        assert(R.Undo() && R.Undo() && !R.GraceTape && R.Page==85 && R.PortWitness==End.PortWitness);
        ++Saves;
    }
};
}

int main()
{
    std::puts("witness,tape,keys,wind,dog,garage_usd,whistle_rescues,radio_rescues,blocked_rescues,saves,ending_mask,max_bytes");
    int Total=0;
    for (bool Live:{false,true}) for (bool Tape:{false,true}) for (int Key=1;Key<=2+int(Tape);++Key)
    for (bool Wind:{false,true}) for (int Dog=1;Dog<=2+int(Wind);++Dog) for (int Cash:{-1,0,1})
    {
        Stats S;
        const int Earn=Key==3;
        for (int Conflicts:{3,4,6,7}) for (bool Accuse:{false,true}) for (bool Hurt:{false,true})
        {
            auto B=Before(false,Cash,false,Conflicts,Accuse,Hurt);
            assert(B.Record(2,true));
            B.WharfSignal=1;
            assert(B.Record(2,true));
            B.PortWitness=Live;
            assert(B.Record(Accuse ? 1:2,true));
            B.GraceTape=Tape;
            const auto Roof=B;
            const int Initial=Roof.Friendship();
            assert(B.Page==86 && B.OptionsNow().Count()==2+int(Tape));
            if (!Tape) assert(!B.Record(3,true));
            assert(B.Record(Key,true));
            B.RoofSignal=Wind;
            const auto Show=B;
            assert(B.Page==87 && Says(B,"свист")==Wind && Says(B,"под башней")==bool(Key==2));
            assert(B.OptionsNow().Count()==2+int(Wind) && B.Friendship()==Initial+Earn);
            const auto Save=B.Encode();
            assert(Save.size()==Roof.Encode().size()+1 && Save[Save.size()-2]==(Wind ? 'a':'1')+Key-1);
            Reading Restored;
            assert(Restored.Decode(Save) && Restored.Encode()==Save && Restored.RoofSignal==Wind);
            if (!Wind) assert(!B.Record(3,true) && B.Encode()==Save);
            assert(B.Record(Dog,true) && B.Page==88 && Says(B,"свист")==bool(Dog==3));
            assert(B.Friendship()==Initial+Earn);
            if (Dog==3)
            {
                auto Broken=B.Encode();
                Broken[Broken.size()-3]=char('0'+Key);
                assert(!Restored.Decode(Broken)); // Нельзя подсунуть команду без удачной попытки.
            }
            for (int Crew:{1,2})
            {
                auto R=B;
                assert(R.Record(Crew,true) && R.Page==89);
                const bool Need=Dog==2 && Crew==2,Radio=Need && Live,Can=!Need || Live;
                assert(R.OptionsNow().Count()==2+int(Can) && Says(R,"катер")==Radio && Says(R,"свист")==bool(Dog==3));
                const auto Prior=R.Encode();
                if (!Can)
                {
                    assert(!R.Record(3,true) && R.Encode()==Prior);
                    ++S.Denied;
                }
                if (Radio) ++S.Radio;
                if (Dog==3 && Crew==2) ++S.Whistle;
                for (int Way=1;Way<=R.OptionsNow().Count();++Way)
                {
                    assert(R.Record(Way,true) && R.Page==90 && *R.Recall());
                    assert(Says(R,"Дежурный")==(Way==3 && Radio));
                    assert(R.Undo() && R.Encode()==Prior && R.RoofSignal==Wind);
                }
                assert(R.Record(Can ? 3:1,true));
                for (int Tell:{1,2}) for (int Reply:{0,1,2}) for (int Captain:{1,2})
                {
                    auto C=R;
                    assert(C.Record(Tell,true) && C.Page==91 && Says(C,"Рома")==bool(Earn));
                    assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                    C.Answered=Reply==1;
                    assert(C.Record(Captain,true));
                    const int Bond=Initial+Earn+(Tell==1 ? 1:-1)+(Reply==2 ? -1:Reply==1 ? 2:1);
                    assert(C.Friendship()==Bond && C.History().GarageDollars==GarageTarget+Cash*50'000);
                    assert(C.History().Bond==(Bond<=-3 ? Trust::Split:Bond>=4 ? Trust::InSync:Trust::Partners));
                    for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                    {
                        auto End=C;
                        assert(End.Record(Last,true) && End.Result());
                        if (Bond>-3 && Captain==2 && Last==2)
                            assert(End.Result()->Id==(Hurt ? Ending::FailedSwim:
                                Bond>=4 && Cash>=0 ? Ending::TwoYearsLater:Ending::TakeBlame));
                        S.Check(End,Roof,Show);
                    }
                }
            }
        }
        assert(S.Whistle==16*(Dog==3) && S.Radio==16*(Dog==2 && Live) && S.Denied==16*(Dog==2 && !Live));
        assert(S.Saves && S.Mask==(Cash<0 ? 0x3bf:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu\n",Live,Tape,Key,Wind,Dog,
            2'000'000+Cash*50'000,S.Whistle,S.Radio,S.Denied,S.Saves,S.Mask,S.Max);
        Total+=S.Saves;
    }
    std::fprintf(stderr,"RoofEndings: %d saves restored, rewound and replayed\n",Total);
}
