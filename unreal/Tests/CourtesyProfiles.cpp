// Образцы для отдельной проверочной копии на Win64. Сохранения пользователя не открываем.
#include "PosadkaCourtesyRun.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaCourtesy;
struct Previous
{
    bool Load(std::string_view Bytes,Reading& B){return B.Decode(Bytes);}
};
void Snapshot(const char* Name,const Reading& Book,const Take& V)
{
    const auto Saved=V.Progress();
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    Previous Older;
    assert(Text.size()<=128 && O.Load(Text,B,Older) && O==Saved && B.Encode()==Book.Encode());
    Take Copy;
    Copy.Begin(B,O);
    assert(Copy.Now==V.Now && V.Pick==Copy.Pick && V.Misses==Copy.Misses && V.Whole==Copy.Whole);
    std::printf("%s,%s,%d,%s\n",Name,Partner(O.Resume) ? "Utug":"Tsarev",int(Copy.Whole),Text.c_str());
}
}

int main()
{
    std::puts("scene,lead,whole,journal");
    for (int Way:{1,2})
    {
        Reading B;
        while (B.Page<53) assert(B.Record(1,true));
        assert(B.Record(Way,true) && B.Record(2,true) && B.Page==55);
        Take V;
        V.Begin(B,{});
        Snapshot(Way==1 ? "deduction":"full",B,V);
        if (Way==1) continue;
        const auto Wait=[&](int Steps)
        {
            for (int I=0;I<Steps;++I) V.Advance(1./60,0,false);
        };
        Wait(600);assert(V.Now==Phase::Switch);Snapshot("switch",B,V);
        V.Advance(1./60,0,false,true);
        Wait(240);assert(V.Now==Phase::Choose);Snapshot("choice",B,V);
        V.Advance(1./60,1,false);
        for (int I=0;I<2;++I)
        {
            V.Advance(1./60,0,true);
            assert(V.Now==Phase::Slip);Wait(120);
        }
        assert(V.Focus());Snapshot("assist",B,V);
        V.Advance(1./60,0,true);Wait(480);assert(V.Ready());Snapshot("review",B,V);
    }
}
