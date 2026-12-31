// №56. Журналы для копии проверки Win64. Пользовательский файл не читается.
#include "PosadkaBraceRun.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaBrace;
struct Previous
{
    bool Load(std::string_view Bytes,Reading& B){return B.Decode(Bytes);}
};
void Snapshot(const char* Name,const Reading& Book,const Order& Saved)
{
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    Previous Older;
    assert(Text.size()<=128 && O.Load(Text,B,Older) && O==Saved && B.Encode()==Book.Encode());
    Take Copy;
    Copy.Begin(B,O);
    assert(Copy.Progress()==Saved);
    std::printf("%s,%d,%d,%s\n",Name,int(Copy.Buddy),int(Copy.GuardHelp),Text.c_str());
}
}

int main()
{
    std::puts("scene,buddy,guard,journal");
    for (int Pick:{1,2})
    {
        Reading B;
        while (B.Page<56) assert(B.Record(B.Page==36 ? Pick:B.Page==55 ? 3-Pick:1,true));
        Snapshot(Pick==1 ? "show":"warning",B,{});
        Snapshot(Pick==1 ? "help":"drop",B,{Phase::Result,2});
        if (Pick==1) continue;
        Snapshot("lift",B,{Phase::Lift,2,0,2});
        Snapshot("pass",B,{Phase::Choose,1});
        Snapshot("heel",B,{Phase::First,1,1});
        Snapshot("elder",B,{Phase::First,1,2});
        Snapshot("review",B,{Phase::Review,2,2});
    }
}
