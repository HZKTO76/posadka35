// №63. Для проверки в отдельной копии Win64 переносится только столбец journal.
#include "PosadkaSoloRun.h"
#include "PosadkaTourRun.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaSolo;

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

// Три очка перед выходом. Прокат Тройки для совместного отчёта оставляет
// на 50 тысяч меньше порога. Платный концерт поднимет кассу выше него.
Reading Arrive(int Tour,bool Stub)
{
    Reading B;
    const bool Knock=Tour==1;
    while (B.Page<63)
    {
        const int I=B.Page;
        const bool Second=I==45 || (Knock ? I==49:I==50) || (I==61 && Tour==3);
        assert(B.Record(I==62 ? Tour:Second ? 2:1,true));
        if (I==60) B.SuiteKnock=Knock;
        if (I==61) B.FullReel=Tour==3;
        if (I==62) B.TicketStub=Stub;
    }
    assert(B.Friendship()==3 && B.OptionsNow().Count()==2+int(Stub && Tour!=2));
    assert(B.History().GarageDollars==(Tour==3 ? 1'950'000:2'050'000));
    return B;
}

void Snapshot(const std::string& Name,const Reading& Book,const Order& Saved={})
{
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    PosadkaTour::Order Tour;
    Previous Older;
    assert(Text.size()<=128 && O.Load(Text,B,Tour,Older) && O==Saved);
    assert(!Tour.Active() && B.Encode()==Book.Encode() && O.Save(B,B.Encode())==Text);
    Take Copy;
    Copy.Begin(B,O);
    if (B.Page==63)
    {
        assert(Copy.Active() && Copy.Progress()==Saved);
        assert(Copy.Now==(O.Passed ? Phase::Verse:O.Pick ? Phase::Count:Phase::Entry));
        assert(Copy.Stub==B.TicketStub && Copy.Told==(B.Choice[62]!=2) && Copy.Knock==B.SuiteKnock);
    }
    else assert(B.Page==64 && !Copy.Active() && !O.Active());
    std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%lld,%.6f,%.6f,%s\n",Name.c_str(),B.Page,
        B.Choice[62],int(B.TicketStub),int(B.SuiteKnock),B.Page==64 ? B.Choice[63]:O.Pick,
        int(O.Passed),int(B.Page==64 ? B.SharedMic:O.Shared),int(O.Assist),B.OptionsNow().Count(),
        B.Friendship(),static_cast<long long>(B.History().GarageDollars),Venue.X,Venue.Y,Text.c_str());
}
}

int main()
{
    std::puts("scene,page,tour,stub,knock,pick,passed,shared,assist,options,trust,usd,x,y,journal");
    for (int Tour:{1,2,3}) for (bool Stub:{false,true})
    {
        const std::string Name=Tour==1 ? "entry_warn":Tour==2 ? "entry_quiet":"entry_report";
        Snapshot(Name+(Stub ? "_stub":"_blur"),Arrive(Tour,Stub));
    }
    const auto B=Arrive(3,true);
    for (int Pick:{1,2,3})
    {
        const std::string Tag=Pick==1 ? "_paid":Pick==2 ? "_free":"_refund";
        Snapshot("count"+Tag,B,{Pick});
        Snapshot("assist"+Tag,B,{Pick,false,false,true});
        if (Pick!=3) Snapshot("solo"+Tag,B,{Pick,true});
        Snapshot("duet"+Tag,B,{Pick,true,true});
        Snapshot("helped"+Tag,B,{Pick,true,true,true});
        // Цифра 3 в старой читке уже означала куплет Утюга.
        for (bool Shared:{false,true})
        {
            auto Next=B;
            assert(Next.Record(Pick,true));
            Next.SharedMic=Shared;
            const char Code=char((Shared ? 'd'-1:'0')+Pick);
            assert(Next.Encode().ends_with(std::string(1,Code)+"."));
            assert(Next.Friendship()==3+int(Pick==3));
            assert(Next.History().GarageDollars==(Pick==1 ? 2'050'000:1'950'000));
            Snapshot(std::string("after_")+Code,Next);
        }
    }
}
