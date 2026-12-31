// №57. Журналы для копии проверки Win64. Пользовательский файл не читается.
#include "PosadkaEightRun.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaEight;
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
    std::printf("%s,%d,%d,%s\n",Name,int(Copy.BagLost),int(Copy.Witness),Text.c_str());
}
}

int main()
{
    std::puts("scene,bag_lost,guard,journal");
    for (int Pick:{1,2})
    {
        Reading B;
        while (B.Page<57) assert(B.Record(B.Page==55 ? Pick:B.Page==36 || B.Page==56 ? 2:1,true));
        Snapshot(Pick==1 ? "guard":"sirens",B,{});
        B.ExitedFirst=static_cast<unsigned char>(Pick);
        Snapshot(Pick==1 ? "shoe":"seat",B,{});
        if (Pick==1) continue;
        Snapshot("ready",B,{Phase::Ready});
        Snapshot("fifth",B,{Phase::Ready,0,1,0});
        Snapshot("hear",B,{Phase::Slip,0,1,1});
        Snapshot("manual",B,{Phase::Ready,0,0,2});
        Snapshot("judge",B,{Phase::Choose,0,1,1});
        Snapshot("wait",B,{Phase::Wait,1,1,0});
        Snapshot("leave",B,{Phase::Leave,2,1,1});
        Snapshot("review",B,{Phase::Review,1,1,2});
    }
}
