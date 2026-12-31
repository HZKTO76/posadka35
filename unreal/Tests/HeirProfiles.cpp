// №65. Снимки для отдельной копии Win64. Переносить только столбец journal.
#include "PosadkaHeirRun.h"
#include "PosadkaCinemaRun.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaHeir;

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

Reading Book(int Copy)
{
    Reading B;
    while (B.Page<65)
    {
        const int N=B.Page;
        assert(B.Record(N==45 || N==50 || N==61 ? 2:1,true));
        if (N==39) B.ScaleMark=true;
        if (N==62) B.TicketStub=true;
        if (N==63) B.SharedMic=true;
    }
    B.CinemaCopy=Copy;
    assert(B.Friendship()==3 && B.OptionsNow().Count()==2+(Copy==3));
    assert(B.Encode().ends_with(std::string("d")+"1ghi"[Copy]+"."));
    return B;
}

std::set<std::string> Names,Files;

void Snapshot(const std::string& Name,const Reading& B,const Order& O={})
{
    const auto Text=O.Save(B,B.Encode());
    Previous Older;
    PosadkaCinema::Order Cinema;
    Order Restored;
    Reading R;
    assert(Text.size()<=128 && Restored.Load(Text,R,Cinema,Older));
    assert(!Cinema.Active() && R.Encode()==B.Encode() && Restored==O && Restored.Save(R,R.Encode())==Text);
    assert(Names.insert(Name).second && Files.insert(Text).second);
    Take V;
    V.Begin(R,Restored);
    if (R.Page==65)
    {
        assert(V.Active() && V.Copy==B.CinemaCopy && V.Progress()==O);
        assert(V.Now==(O.Pick ? Phase::Copying:O.Heard ? Phase::Choose:O.Missed ? Phase::Desk:Phase::Entry));
    }
    else assert(R.Page==66 && !V.Active() && !O.Active());
    std::printf("%s,%d,%c,%d,%d,%d,%d,%d,%d,%lld,%.6f,%.6f,%.6f,%.6f,%s\n",Name.c_str(),
        R.Page,"1ghi"[R.CinemaCopy],int(O.Missed),int(O.Heard),int(O.Help),O.Pick ? O.Pick:R.Choice[65],
        R.OptionsNow().Count(),R.Friendship(),static_cast<long long>(R.History().GarageDollars),
        Venue.X,Venue.Y,Meet.X,Meet.Y,Text.c_str());
}
}

int main()
{
    std::puts("scene,page,code64,missed,heard,help,pick,options,trust,usd,x,y,roma_x,roma_y,journal");
    for (int Copy=0;Copy<4;++Copy)
    {
        const auto B=Book(Copy);
        const auto Tag=std::string("_")+"1ghi"[Copy];
        Snapshot("entry"+Tag,B);
        Snapshot("miss"+Tag,B,{false,false,0,true});
        for (bool Help:{false,true})
        {
            const auto Suffix=Tag+(Help ? "_help":"_manual");
            Snapshot("choose"+Suffix,B,{true,Help});
            for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
                Snapshot("copy"+std::to_string(Pick)+Suffix,B,{true,Help,Pick});
        }
        // Запись помощи исчезает после звонка. В №66 остаётся решение Царёва.
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        {
            auto Next=B;
            assert(Next.Record(Pick,true) && Next.Friendship()==3+(Pick==3));
            assert(Next.History().GarageDollars==B.History().GarageDollars);
            Snapshot("after"+std::to_string(Pick)+Tag,Next);
        }
    }
    assert(Names.size()==43 && Files.size()==43);
}
