// №80. Улики изменяют дорогу и реплики. Проверь, что очки доверия
// начислены один раз за совместную съёмку и не теряются после №91.
#include "PosadkaChapters.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

int main()
{
    using PosadkaChapters::Reading;
    int Cases=0,Mask=0;
    std::puts("ticket,choice,letter,order,route_mask,final_saves,ending_mask,max_bytes");
    for (bool Stub:{false,true}) for (int Pick=1;Pick<=2+Stub;++Pick)
    for (bool Letter:{false,true}) for (bool Photo:{false,true})
    {
        int Saves=0,Seen=0,Ways=0;
        std::size_t Bytes=0;
        // Две границы доверия из SpoolReply, с конфликтом в №26 и без.
        for (bool Low:{false,true}) for (bool Hurt:{false,true}) for (bool Echo:{false,true})
        {
            Reading B;
            for (int I=0;I<80;++I)
            {
                const bool Argue=I==4 || I==12 || I==22 || (Low && (I==24 || I==45 || I==49));
                assert(B.Record(Argue || I==50 || (I==26 && Hurt) ? 2:I==79 ? 3:1,true));
                if (I==76) B.KeyEcho=Echo;
                if (I==78) B.RailMark=true;
            }
            B.SteadyLift=Stub;
            const auto Old=B.Encode();
            const int Trust=B.Friendship();
            assert(B.Record(Pick,true) && B.CanReply() && B.Friendship()==Trust+(Pick==3));
            B.LetterIntact=Letter;B.ExitOrder=Photo;
            const auto Film=B.Encode();
            assert(B.OptionsNow().Count()==2+int(Echo));
            assert(Film[Film.size()-2]==(Photo ? Letter ? 'm':'j':Letter ? 'g':'1')+Pick-1);
            for (int Road=1;Road<=B.OptionsNow().Count();++Road)
            {
                Ways|=1<<(Road-1);
                Reading W;assert(W.Decode(Film) && W.Record(Road,true));
                if (Road==3) assert(W.FatherRow() && std::string_view(W.Recall()).find("Отец Бпанчика")!=std::string_view::npos);
                while (W.Page<91) assert(W.Record(1,true));
                for (int Reply:{0,1,2}) for (int Captain:{1,2})
                {
                    auto C=W;
                    assert(C.CanReply() && C.Record(Reply==2 ? 2:1,true));
                    C.Answered=Reply==1;
                    assert(C.Record(Captain,true));
                    for (int Last=1;Last<=C.OptionsNow().Count();++Last)
                    {
                        auto End=C;assert(End.Record(Last,true) && End.Result());
                        const auto Saved=End.Encode();
                        Reading Check;
                        assert(Saved.size()<=128 && Check.Decode(Saved) && Check.Encode()==Saved);
                        assert(Check.SteadyLift==Stub && Check.Answered==(Reply==1));
                        assert(Check.ExitOrder==Photo && Check.LetterIntact==Letter);
                        assert(Check.Result() && Check.Result()->Id==End.Result()->Id);
                        auto Plain=End;Plain.LetterIntact=Plain.ExitOrder=false;
                        assert(Plain.Result()->Id==End.Result()->Id && Plain.Friendship()==Check.Friendship());
                        assert(Plain.History().GarageDollars==Check.History().GarageDollars);
                        Seen|=1<<(int(Check.Result()->Id)-1);
                        Bytes=std::max(Bytes,Saved.size());
                        while (Check.Page>81) assert(Check.Undo());
                        assert(Check.Encode()==Film && Check.Undo() && Check.Encode()==Old);
                        assert(!Check.ExitOrder && !Check.LetterIntact && Check.Friendship()==Trust);
                        ++Saves;
                    }
                }
            }
        }
        assert(Ways==7 && Saves && Seen==0x3ff);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%zu\n",Stub,Pick,Letter,Photo,Ways,Saves,Seen,Bytes);
        Mask|=Seen;Cases+=Saves;
    }
    assert(Mask==0x3ff);
    std::fprintf(stderr,"ReelEndings: %d saves restored and rewound, 7 + 3 outcomes\n",Cases);
}
