// №90. Слышимость часов не меняет доверие сама по себе.
// Кто сообщил другу о диске, тот может передать и запись разговора.
#include "WharfProfiles.h"
#include "PosadkaPardonRun.h"

using namespace WharfProfiles;
namespace
{
bool Contains(const Reading& B,std::string_view Text)
{
    return std::string_view(B.Recall()).find(Text)!=std::string_view::npos;
}
void Longest()
{
    const auto Entry=std::string("R/K/E30/B29/L20/D28/S26/P35C3/0E/")+
        "111133133113211111211112133233332"+std::string(51,'1')+"abc223.";
    Reading B;
    assert(Entry.size()==124 && B.Decode(Entry));
    for (char C:std::string("12ab"))
    {
        auto R=B;
        const auto S=Entry.substr(0,Entry.size()-1)+C+'.';
        assert(R.Decode(S) && R.Encode()==S && R.PardonClock==(C=='a' || C=='b'));
        assert(R.Record(1,true) && R.Record(1,true) && R.Record(1,true));
        Reading Q;
        assert(R.Encode().size()==128 && Q.Decode(R.Encode()) && Q.Result() && Q.Encode()==R.Encode());
        while (Q.Page>90) assert(Q.Undo());
        assert(Q.Encode()==Entry && !Q.PardonClock);
    }
    for (char C:std::string("03ch/"))
    {
        auto R=B;
        assert(!R.Decode(Entry.substr(0,Entry.size()-1)+C+'.') && R.Encode()==Entry);
    }
}
}
int main()
{
    Longest();
    int Mask=0,Total=0;
    std::puts("rescue,roma,heard,warned,garage_usd,saves,ending_mask,split,partners,in_sync");
    for (int Rescue:{1,2,3,4}) for (bool Roma:{false,true}) for (bool Heard:{false,true})
    for (int Tell:{1,2}) for (int Cash:{-1,0,1})
    {
        int Group=0,Saves=0,Split=0,Partners=0,Sync=0;
        for (int Disputes:{2,3,4,5,6,7}) for (bool Accuse:{false,true}) for (bool Hurt:{false,true})
        {
            auto R=Before(false,Cash,false,Disputes,Accuse,Hurt);
            assert(R.Record(2,true));R.WharfSignal=1;
            assert(R.Record(2,true));R.PortWitness=Rescue==4;
            assert(R.Record(1,true));R.GraceTape=true;
            assert(R.Record(Roma ? 3:1,true));R.RoofSignal=true;
            assert(R.Record(Rescue==4 ? 2:3,true) && R.Record(2,true));
            assert(R.Record(Rescue==4 ? 3:Rescue,true) && PosadkaPardon::Shore(R)==Rescue);
            const auto Shore=R.Encode();
            const int Initial=R.Friendship();
            assert(R.Record(Tell,true));R.PardonClock=Heard;
            assert(R.Page==91 && R.CanReply() && R.Friendship()==Initial+(Tell==1 ? 1:-1));
            assert(Contains(R,"Рома")==Roma && Contains(R,"час")==Heard);
            for (int Answer:{0,1,2}) for (int Captain:{1,2})
            {
                auto End=R;
                assert(End.Record(Answer==2 ? 2:1,true));End.Answered=Answer==1;
                assert(End.Record(Captain,true));
                const int Score=R.Friendship()+(Answer==2 ? -1:Answer==1 ? 2:1);
                for (int Way=1;Way<=End.OptionsNow().Count();++Way)
                {
                    auto E=End;assert(E.Record(Way,true));
                    Reading Load;
                    const auto File=E.Encode();
                    assert(Load.Decode(File) && Load.Encode()==File && Load.PardonClock==Heard);
                    assert(Load.Friendship()==Score && Load.Answered==E.Answered);
                    assert(Load.Result()->Id==E.Result()->Id && Load.History().GarageDollars==GarageTarget+Cash*50000);
                    const auto Bond=Load.History().Bond;
                    if (Score>=4) {assert(Bond==Trust::InSync);++Sync;}
                    else if (Score<=-3) {assert(Bond==Trust::Split);++Split;}
                    else {assert(Bond==Trust::Partners);++Partners;}
                    Group|=1<<(int(Load.Result()->Id)-1);
                    while (Load.Page>91) assert(Load.Undo());
                    assert(Load.Encode()==R.Encode() && Load.PardonClock==Heard);
                    assert(Load.Undo() && Load.Encode()==Shore && !Load.PardonClock);
                    ++Saves;
                }
            }
        }
        Total+=Saves;Mask|=Group;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Rescue,Roma,Heard,Tell==1,2000000+Cash*50000,
                    Saves,Group,Split,Partners,Sync);
    }
    assert(Mask==0x3ff);
    std::fprintf(stderr,"PardonEndings: %d round trips, seven endings and three provisional\n",Total);
}
