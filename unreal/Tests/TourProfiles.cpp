// Точные состояния для отдельной копии UE. Не устанавливают выбор за игрока.
#include "PosadkaTourRun.h"
#include "PosadkaSuiteRun.h"
#include <cassert>
#include <cstdio>
using namespace PosadkaTour;
int main()
{
    std::puts("scene,clip,full,knock,seen,pick,slip,usd,x,y,journal");
    for (int Clip:{1,2}) for (bool Full:{false,true})
    {
        Reading B;
        while (B.Page<62) assert(B.Record(B.Page==61 ? Clip:1,true));
        B.FullReel=Full;B.SuiteKnock=Clip==1;
        const auto Add=[&](const char* Scene,Order O)
        {
            const auto Text=O.Save(B,B.Encode());
            Reading R;
            assert(Text.size()<=128 && (!O.Active() || (O.Valid(B) && Text.starts_with("T62/"))));
            assert(R.Decode(Text.substr(O.Active() ? 9:0)) && R.Encode()==B.Encode());
            std::printf("%s_%s_%s,%d,%d,%d,%d,%d,%d,%lld,%.6f,%.6f,%s\n",Scene,
                Clip==1 ? "yard":"chrome",Full ? "full":"partial",Clip,int(Full),int(B.SuiteKnock),
                O.Seen,O.Pick,O.Slip,static_cast<long long>(B.History().GarageDollars),
                PosadkaSuite::Venue.X,PosadkaSuite::Venue.Y,Text.c_str());
        };
        Add("entry",{});
        Add("paper",{1});
        Add("match",{3});
        Add("decision",{Full ? 7:3,0,0,true});
        Add("warn",{3,1,0,true});
        Add("quiet",{3,2,1,true});
        if (Full)
        {
            Add("report",{7,3,0,true});
            Add("retry",{7,3,2,true});
            Add("refund",{7,3,1,true});
        }
    }
}
