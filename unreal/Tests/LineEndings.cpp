// №81. Старые цифры и пять новых записей должны дожить до развязки.
// Проверяем инварианты относительно той же дороги в старой читке.
#include "PosadkaLineRun.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaLine;
    int Total=0,All=0;
    std::puts("pass,photo,letter,saves,ending_mask,max_bytes");
    for (auto P:{Pass::Early,Pass::Swap,Pass::Clean,Pass::Scrape,Pass::Box})
    for (bool Photo:{false,true}) for (bool Letter:{false,true})
    {
        if (P==Pass::Early && !Photo) continue;
        int Seen=0,Saves=0;
        std::size_t Bytes=0;
        for (bool Low:{false,true}) for (bool Hurt:{false,true}) for (int Cut:{1,2,3})
        {
            Reading B;
            for (int I=0;I<81;++I)
            {
                const bool Argue=I==4 || I==12 || I==22 || (Low && (I==24 || I==45 || I==49));
                assert(B.Record(Argue || I==50 || (I==26 && Hurt) ? 2:I==79 ? 3:I==80 ? Cut:1,true));
                if (I==76) B.KeyEcho=true;
                if (I==78) B.RailMark=true;
                if (I==79) B.SteadyLift=true;
            }
            B.ExitOrder=Photo;B.LetterIntact=Letter;
            const auto Old=B.Encode();
            const int Road=P==Pass::Box ? 3:P==Pass::Clean || P==Pass::Scrape ? 2:1;
            assert(B.OptionsNow().Count()==3 && B.Record(Road,true));
            B.Road81=int(P);
            const auto Drive=B.Encode();
            assert(Drive[Drive.size()-2]=='p'+int(P)-1);
            while (B.Page<91) assert(B.Record(1,true));
            for (int Reply:{0,1,2}) for (int Captain:{1,2})
            {
                auto C=B;
                assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                C.Answered=Reply==1;
                assert(C.Record(Captain,true));
                for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                {
                    auto End=C;
                    assert(End.Record(Last,true) && End.Result());
                    const auto Saved=End.Encode();
                    Reading Check,Legacy;
                    assert(Saved.size()<=128 && Check.Decode(Saved) && Check.Encode()==Saved);
                    assert(Check.Road81==int(P) && Check.Choice[81]==Road);
                    assert(Check.ExitOrder==Photo && Check.LetterIntact==Letter);
                    End.Road81=0;
                    assert(Legacy.Decode(End.Encode()) && Legacy.Road81==0);
                    assert(Check.Result() && Legacy.Result() && Check.Result()->Id==Legacy.Result()->Id);
                    assert(Check.Friendship()==Legacy.Friendship());
                    assert(Check.History().GarageDollars==Legacy.History().GarageDollars);
                    Seen|=1<<(int(Check.Result()->Id)-1);
                    Bytes=std::max(Bytes,Saved.size());
                    while (Check.Page>82) assert(Check.Undo());
                    assert(Check.Encode()==Drive && *Check.Recall());
                    assert(Check.Undo() && !Check.Road81 && Check.Encode()==Old);
                    ++Saves;
                }
            }
        }
        assert(Saves && Seen==0x3ff);
        std::printf("%d,%d,%d,%d,%d,%zu\n",int(P),Photo,Letter,Saves,Seen,Bytes);
        Total+=Saves;All|=Seen;
    }
    assert(All==0x3ff);
    std::fprintf(stderr,"LineEndings: %d saves compared with legacy, 7 + 3 outcomes\n",Total);
}
