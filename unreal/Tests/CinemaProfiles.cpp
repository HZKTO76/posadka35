// №64. Профили для отдельной копии Win64. В файл игры переносится только journal.
#include "PosadkaCinemaRun.h"
#include "PosadkaSoloRun.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaCinema;

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

Reading Book(char Code,bool Mark)
{
    Reading B;
    while (B.Page<63)
    {
        const int I=B.Page;
        assert(B.Record(I==45 || I==50 || I==61 ? 2:1,true));
        if (I==39) B.ScaleMark=Mark;
        if (I==62) B.TicketStub=true;
    }
    const int Pick=Code-(Code>='d' ? 'd':'1')+1;
    assert(B.Record(Pick,true));
    B.SharedMic=Code>='d';
    assert(B.Encode().ends_with(std::string(1,Code)+"."));
    assert(B.Friendship()==3+(Pick==3));
    return B;
}

std::set<std::string> Names,Files;

void Snapshot(const std::string& Name,const Reading& B,const Order& O={})
{
    const auto Journal=B.Encode();
    const auto Text=O.Save(B,Journal);
    Previous Older;
    PosadkaSolo::Order Solo;
    Order Restored;
    Reading R;
    assert(Text.size()<=128 && Restored.Load(Text,R,Solo,Older));
    assert(Names.insert(Name).second && Files.insert(Text).second);
    assert(!Solo.Active() && R.Encode()==B.Encode() && Restored==O && Restored.Save(R,R.Encode())==Text);
    for (bool Driver:{false,true})
    {
        Take V;
        V.Begin(R,Restored,Driver);
        if (R.Page==65) {assert(!V.Active() && !O.Active());continue;}
        assert(V.Active() && R.Page==64 && V.Shared==(R.SharedMic || R.Extra(63)));
        if (Restored.Active())
        {
            assert(V.Progress()==Restored && V.Friend==Restored.Friend);
            assert(V.Now==(O.Pick ? Phase::Export:Phase::Desk));
        }
        else assert(V.Now==Phase::Entry && V.Friend==Driver);
    }
    const auto Operator=R.Page==65 ? "-":!O.Active() ? "either":O.Friend ? "Utug":"Tsarev";
    const char Code=Journal[Journal.size()-1-(B.Page-63)];
    std::printf("%s,%d,%c,%d,%s,%d,%d,%d,%d,%d,%d,%lld,%.6f,%.6f,%s\n",Name.c_str(),R.Page,Code,
        int(R.ScaleMark),Operator,O.Seen,O.Clean,O.Missed,O.Active() ? O.Pick:R.CinemaCopy,
        R.OptionsNow().Count(),R.Friendship(),static_cast<long long>(R.History().GarageDollars),
        Venue.X,Venue.Y,Text.c_str());
}
}

int main()
{
    std::puts("scene,page,code63,mark,operator,seen,clean,missed,copy,options,trust,usd,x,y,journal");
    for (char Code:std::string_view("123def")) for (bool Mark:{false,true})
        Snapshot(std::string("entry_")+Code+(Mark ? "_mark":""),Book(Code,Mark));
    const auto B=Book('d',true);
    for (bool Friend:{false,true})
    {
        const std::string Tag=Friend ? "_mirror":"_audio";
        const int Bit=Friend ? 2:1;
        Snapshot("miss"+Tag,B,{0,0,Friend,0,Bit});
        Snapshot("assisted"+Tag,B,{Bit,0,!Friend});
        Snapshot("clean"+Tag,B,{Bit,Bit,!Friend});
        Snapshot("retake"+Tag,B,{3,3-Bit,Friend});
        Snapshot("automatic"+Tag,B,{3,0,Friend});
        Snapshot("matched"+Tag,B,{3,3,Friend});
        Snapshot("cut"+Tag,B,{3,0,Friend,1});
        Snapshot("disc"+Tag,B,{3,Bit,Friend,2});
        Snapshot("sync"+Tag,B,{3,3,Friend,3});
    }
    // Только последняя запись открывает третий ответ Роме. Сама подготовка
    // диска не меняет ни отношения, ни сумму в гараже.
    for (int Copy=0;Copy<4;++Copy)
    {
        auto Next=B;
        assert(Next.Record(1,true));
        Next.CinemaCopy=Copy;
        const char Code="1ghi"[Copy];
        assert(Next.Encode().ends_with(std::string(1,Code)+"."));
        assert(Next.OptionsNow().Count()==2+(Copy==3) && Next.Friendship()==3);
        assert(Next.History().GarageDollars==B.History().GarageDollars);
        Snapshot(std::string("after_")+Code,Next);
    }
    assert(Names.size()==34 && Files.size()==34);
}
