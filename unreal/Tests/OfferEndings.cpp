// №91. Что меняет обещание Черемных при одной и той же предыстории.
#include "WharfProfiles.h"
using namespace WharfProfiles;
int main()
{
    int Mask=0,Total=0,Changed=0;
    std::puts("roma,cash,trust_before,trust_alone,trust_protocol,violent,captain,alone_mask,protocol_mask");
    for (bool Roma:{false,true}) for (int Cash:{-1,0,1})
    for (int Quarrels:{2,3,4,5,6,7}) for (bool Accuse:{false,true}) for (bool Hurt:{false,true})
    {
        auto B=Before(false,Cash,false,Quarrels,Accuse,Hurt);
        assert(B.Record(1,true) && B.Record(1,true) && B.Record(1,true));
        B.GraceTape=true;
        assert(B.Record(Roma ? 3:1,true));
        while (B.Page<91) assert(B.Record(1,true));
        B.PardonClock=true;
        const auto Source=B.Encode();
        const int TrustBefore=B.Friendship();
        for (int V:{1,2})
        {
            const auto Paths=[&](int Choice)
            {
                auto R=B;
                assert(R.HasLawyerCall() && R.Record(Choice,false));
                const int Net=TrustBefore+(Choice==2 ? -1:1);
                assert(R.Friendship()==Net && R.Record(V,false));
                const auto Bond=Net>=4 ? Trust::InSync:Net<=-3 ? Trust::Split:Trust::Partners;
                assert(R.History().Bond==Bond && !R.Answered);
                int Options=0;
                for (int Way=1;Way<=R.OptionsNow().Count();++Way)
                {
                    auto End=R;assert(End.Record(Way,true));
                    Reading Load;
                    const auto File=End.Encode();
                    assert(Load.Decode(File) && Load.Encode()==File && Load.Result() && File.size()<=128);
                    assert(Load.Result()->Id==End.Result()->Id && Load.Friendship()==Net);
                    assert(Load.History().GarageDollars==GarageTarget+Cash*50000);
                    Options|=1<<(int(Load.Result()->Id)-1);
                    assert(Load.Undo() && Load.Undo() && Load.Undo());
                    assert(Load.Encode()==Source && !Load.Answered && Load.HasLawyerCall());
                    ++Total;
                }
                return Options;
            };
            const int Alone=Paths(2),Protocol=Paths(3);
            Mask|=Protocol;
            Changed+=Alone!=Protocol;
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Roma,2000000+Cash*50000,TrustBefore,
                        TrustBefore-1,TrustBefore+1,Hurt,V,Alone,Protocol);
        }
    }
    std::fprintf(stderr,"OfferEndings: %d restores, %d changed pairs, mask %x\n",Total,Changed,Mask);
    assert(Changed>0 && Mask==0x3ff);
}
