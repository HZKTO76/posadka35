// Два источника в №76. Подтверждение, холодная загрузка и последствия
// одинаковы при 30, 60 и 120 Гц. Ни одного нового голоса для этой ветки.
#include "PosadkaSilenceSound.h"
#include "PosadkaSilenceStage.h"
#include "PosadkaLotRun.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaSilence;
struct Prior {bool Load(std::string_view S,Reading& B){return B.Decode(S);}};

Reading Recordings(bool Demo,bool Help,bool Last)
{
    Reading B;
    while (B.Page<76)
    {
        const int N=B.Page;
        assert(B.Record((N==71 && Demo) || (N==72 && !Help) ? 2:1,true));
        if (N==73) B.LastCall=Last;
    }
    assert(B.BothTakes()==(Demo && Help && Last));
    return B;
}

void Reject(const Reading& B)
{
    const auto Original=B.Encode();
    for (char C:{'P','Q'})
    {
        auto Bad=Original;
        Bad.insert(Bad.size()-1,1,C);
        Reading Check=B;
        assert(!Check.Decode(Bad) && Check.Encode()==Original);
        Prior P;
        Order O;
        assert(!O.Load("S76/11P/"+Original,Check,P) && !O.Active() && Check.Encode()==Original);
    }
}

void Run(int Hz,bool Mark,bool Private)
{
    const auto B=Recordings(true,true,true);
    const auto Original=B.Encode();
    Take V;
    V.Begin(B,{true,true,0,Mark});
    assert(V.Now==Phase::Choice);
    const double Dt=1./Hz;
    V.Advance(Dt,3,true);V.Advance(Dt,0,true,true);
    assert(!V.Pick && !V.PrivateWords);
    V.Advance(Dt,Private ? 0:3,Private);
    assert(V.Now==Phase::After && V.Pick==3 && V.PrivateWords==Private);
    const auto File=V.Save(B,"");
    assert(File.size()==Original.size()+8 && File.size()<=128 && File[6]==(Private ? 'P':'3'));
    Order O;
    Reading Back;
    Prior P;
    assert(O.Load(File,Back,P) && O==V.Progress() && Back.Encode()==Original);
    V.Begin(Back,O);
    assert(V.Now==Phase::After && V.MixWithFather()!=Private);
    assert(std::string_view(V.Say(0).Id)==(Private ? "m76_alone":"m76_phone"));
    const auto Sound=Foley::Sound(V);
    int Motors=0;
    for (int I=0;!V.Ready();++I)
    {
        assert(I<12*Hz && V.Now==Phase::After);
        if (V.Part()==3 && Private)
        {
            assert(!V.Audible() && Camera(V).Cut==673 && !Live(V));
            assert(std::string_view(V.Say().Text)==PosadkaSilence::Motors.Text);
            ++Motors;
        }
        V.Advance(Dt,0,false);
    }
    assert(Motors==(Private ? Hz*14/5:0));
    assert(Back.Record(O.Pick,true));
    Back.PrivateWords=O.PrivateWords;Back.KeyEcho=O.Marked;
    const auto Disk=Back.Encode();
    const char Code=Private ? (Mark ? 'Q':'P'):(Mark ? 'z':'3');
    assert(Disk.size()==Original.size()+1 && Disk[Disk.size()-2]==Code);
    Reading Loaded;
    assert(Loaded.Decode(Disk) && Loaded.Encode()==Disk && Loaded.KeyEcho==Mark);
    assert(Loaded.SpokePrivately()==Private && Loaded.FamilyTake());
    assert((std::string_view(Loaded.Recall()).find("Я знаю")!=std::string_view::npos)==Private);
    PosadkaLot::Take Next;
    Next.Begin(Loaded,{});
    assert(std::string_view(Next.Say().Id)==(Private ? "m77_hush":"m77_number"));
    assert(Loaded.Undo() && !Loaded.KeyEcho && !Loaded.PrivateWords && Loaded.Encode()==Original);
    V.Advance(Dt,0,false,true);
    assert(V.Now==Phase::Choice && !V.Pick && !V.PrivateWords && V.Marked==Mark);
    V.Advance(Dt,Private ? 3:0,!Private);
    assert(V.PrivateWords!=Private && V.MixWithFather()==Private && Foley::Sound(V)!=Sound);
    std::printf("%d,%d,%d,%c,%zu,%zu,%d,%s\n",Hz,Mark,Private,Code,File.size(),Disk.size(),Motors,Next.Say().Id);
}
}

int main()
{
    std::puts("hz,keys,private,code,checkpoint_bytes,chapter_bytes,quiet_frames,next_line");
    for (int Hz:{30,60,120})
    {
        for (bool Demo:{false,true}) for (bool Help:{false,true}) for (bool Last:{false,true})
        {
            const auto B=Recordings(Demo,Help,Last);
            if (B.BothTakes()) continue;
            Reject(B);
            PosadkaSilence::Take V;
            V.Begin(B,{true,true});
            V.Advance(1./Hz,0,true);
            assert(!V.Pick && !V.PrivateWords);
        }
        for (bool Mark:{false,true}) for (bool Private:{false,true}) Run(Hz,Mark,Private);
    }
}
