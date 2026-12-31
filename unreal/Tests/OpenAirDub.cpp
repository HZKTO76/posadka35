// №48. c++ -std=c++20 -O2 Tests/OpenAirDub.cpp Source/Posadka35/PosadkaMaster.cpp -o /tmp/OpenAirDub
// /tmp/OpenAirDub [путь/к/r02.mp3]. Контрольные импульсы в памяти, без записи речи.
#include "../Source/Posadka35/PosadkaOpenAirLines.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>

namespace
{
using namespace PosadkaOpenAir;
using namespace PosadkaOpenAir::Dialogue;
using Pcm=std::vector<int16_t>;
using Recording=std::vector<uint8_t>;
constexpr int Span=Limit*96;
constexpr int Contact=768;

Recording Pulse(int Ms)
{
    Recording Data(Ms*48);
    for (int J=0;J<64;++J)
    {
        // Двуполярная метка ±16384 после плавного входа микшера.
        Data[Contact+J*2+1]=J<32 ? 64:192;
    }
    return Data;
}

void Invalid()
{
    const Line L{{"m48_both",Voice::Tsarev},0,""};
    const Pcm Dry(Span,392);
    auto Bed=Dry;
    auto Data=Pulse(Limit+1);
    assert(!Overlay(Bed,L,nullptr,4800));
    for (size_t Bytes:{size_t(0),size_t(4798),size_t(4801),size_t(Limit*48+2)})
        assert(!Overlay(Bed,L,Data.data(),Bytes));
    for (auto Sig:{"RIFF","OggS","ID3","fLaC"})
    {
        auto Wrong=Pulse(100);
        std::copy_n(Sig,std::char_traits<char>::length(Sig),Wrong.begin());
        assert(!Overlay(Bed,L,Wrong.data(),Wrong.size()));
    }
    for (int Value:{0,179,32767,-32768})
    {
        Recording Wrong(4800);
        for (size_t I=0;I<Wrong.size();I+=2)
        {
            Wrong[I]=uint8_t(Value);
            Wrong[I+1]=uint8_t(uint16_t(Value)>>8);
        }
        assert(!Overlay(Bed,L,Wrong.data(),Wrong.size()));
    }
    for (int At:{-1,1,Limit,Limit*4})
    {
        auto Off=L;
        Off.StartMs=At;
        assert(!Overlay(Bed,Off,Data.data(),4800));
    }
    assert(!Overlay(Bed,Line{{},0,""},Data.data(),4800) && Bed==Dry);
    assert(Overlay(Bed,L,Data.data(),Limit*48));
    assert(Bed!=Dry && Bed.front()==Dry.front() && Bed.back()==Dry.back());
}

void Bounds(const Pcm& Bed,const Pcm& Clip,int Index,Voice Role,int Ms)
{
    const int First=Index*Span,End=First+Span;
    assert(Bed.size()==Clip.size() && int(Clip.size())>=End);
    if (!Ms)
    {
        assert(std::equal(Bed.begin()+First,Bed.begin()+End,Clip.begin()+First));
        return;
    }
    const int Stop=First+Ms*96;
    assert(std::equal(Bed.begin()+Stop,Bed.begin()+End,Clip.begin()+Stop));
    for (int Ch:{0,1})
    {
        assert(Bed[First+Ch]==Clip[First+Ch] && Bed[Stop-2+Ch]==Clip[Stop-2+Ch]);
        const int Percent=Role==Voice::Tsarev ? (Ch ? 56:60):Role==Voice::Utug ? (Ch ? 60:55):
            Role==Voice::Anton ? (Ch ? 58:55):48;
        for (int Offset:{0,64})
        {
            const int N=First+(Contact+Offset)*2+Ch;
            const int Room=int(Bed[N])*(4800-Contact-Offset)/4800;
            assert(Clip[N]==Room+(Offset ? -16384:16384)*Percent/100);
        }
    }
}

int Calls=0;
std::set<std::string_view> Found;
void Visit(Take V,const PosadkaSound::Master* Music)
{
    const auto Clean=Foley::Sound(V,Music);
    const auto Missing=Render(V,Music,[](Pcm&,const Line&){return false;});
    assert(Missing==Clean);
    const auto InvalidClip=Render(V,Music,[](Pcm& B,const Line& L)
    {
        const Recording Silent(4800);
        return Overlay(B,L,Silent.data(),Silent.size());
    });
    assert(InvalidClip==Clean);
    const bool Review=V.Now==Phase::Review;
    const auto Bed=Review ? Pcm(Span):Clean;
    assert(Bed.size()%Span==0);
    for (int Parity:{0,1})
    {
        bool Seen[4]{};
        const int Duration=Parity ? 100:1820;
        const auto Data=Pulse(Duration);
        const auto Clip=Render(V,Music,[&](Pcm& B,const Line& L)
        {
            ++Calls;
            Found.insert(L.Part.Key);
            const int Index=L.StartMs/Limit;
            assert(Index>=0 && Index<4 && !Seen[Index]);
            Seen[Index]=true;
            Take At=V;
            At.T=.001*L.StartMs;
            assert(At.Speaker()==L.Part.Role && std::string_view(At.Line())==L.Text);
            if (Index%2!=Parity) return false;
            return Overlay(B,L,Data.data(),Data.size());
        });
        if (Review && Parity)
        {
            assert(Seen[0] && Clip.empty());
            continue;
        }
        for (int Slot=0;Slot<int(Bed.size()/Span);++Slot)
        {
            V.T=2.*Slot;
            const Voice Role=V.Speaker();
            assert(Seen[Slot]==(Role!=Voice::None));
            Bounds(Bed,Clip,Slot,Role,Seen[Slot] && Slot%2==Parity ? Duration:0);
        }
        if (V.Now==Phase::Answer || V.Now==Phase::Idle || V.Now==Phase::Choose)
            assert(Clip==Clean);
    }
}

void Adjacent()
{
    Take V;
    V.Single=true;V.Pick=1;V.Cut(Phase::Play);
    const auto Data=Pulse(Limit);
    const auto Bed=Foley::Sound(V);
    int Repeats=0;
    const auto Clip=Render(V,nullptr,[&](Pcm& B,const Line& L)
    {
        if (std::string_view(L.Part.Key)=="m48_crowd_city") ++Repeats;
        return Overlay(B,L,Data.data(),Data.size());
    });
    assert(Repeats==2);
    for (int Slot=0;Slot<4;++Slot)
        Bounds(Bed,Clip,Slot,Slot%2 ? Voice::Crowd:Voice::Tsarev,Limit);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    PosadkaSound::Master Music;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        Recording Bytes(PosadkaSound::Master::Bytes);
        if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) || File.peek()!=EOF ||
            !Music.Load(Bytes.data(),int(Bytes.size()))) return 1;
    }
    Invalid();
    Adjacent();
    int Routes=0;
    for (int Prev:{1,2,3}) for (bool Saved:{false,true}) for (int Pick=1;Pick<=1+int(Saved);++Pick)
        for (int Deal:{1,2})
        {
            ++Routes;
            Take V;
            V.Coin=Saved;V.Single=Prev==2;V.Tow=Prev==3;V.Pick=Pick;V.Deal=Deal;
            for (int I=0;I<=int(Phase::Review);++I)
            {
                V.Cut(Phase(I));
                Visit(V,&Music);
            }
        }
    assert(Routes==18 && Found.size()==29 && Calls==18*2*(3+1+1+1+4+3+1));
    std::puts("master,routes,keys,lookups");
    std::printf("%d,%d,%zu,%d\n",int(Music.Ready()),Routes,Found.size(),Calls);
}
