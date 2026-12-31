// №63. Дубль 3 из SoloReview. Игра сводит доставленные голоса, шумы и музыку.
#include "SoloTakes.h"
#include "SoloReview.h"
#include <bit>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>

namespace
{
using namespace PosadkaSolo;
using Audio=std::vector<uint8_t>;
using Voices=std::map<std::string,Audio>;
using Bed=std::vector<int16_t>;

Audio Read(const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    assert(In.good());
    return Audio(std::istreambuf_iterator<char>(In),{});
}

Voices Check(const std::filesystem::path& Root)
{
    Voices All;
    for (const auto& W:Sheet)
    {
        assert(!W.Silent && W.Actor!=Voice::None);
        assert(All.emplace(W.Id,Read(Root/(std::string(W.Id)+".pcm"))).second);
    }
    std::set<std::string> Used;
    int Slots=0;
    SoloTakes([&](const char*,const Take& V)
    {
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const auto& D=All.at(W.Id);
            Bed Empty(96*Dialogue::Limit);
            assert(Dialogue::Overlay(Empty,{W,0},D.data(),D.size()));
            assert(std::any_of(Empty.begin(),Empty.end(),[](int X){return X!=0;}));
            Used.insert(W.Id);
            ++Slots;
        }
    });
    assert(Slots==59 && All.size()==32 && Used.size()==All.size());
    return All;
}
}

int main(int argc,char** argv)
{
    if (argc!=5) return 2;
    static_assert(std::endian::native==std::endian::little);
    const auto All=Check(argv[1]);
    const auto Song=Read(argv[2]);
    PosadkaSound::Master Master;
    assert(Song.size()==Master.Bytes && Master.Load(Song.data(),Master.Bytes));
    std::ofstream Pcm(argv[3],std::ios::binary),Log(argv[4]);
    Log<<"start_ms,phase,key,speaker,pcm_frames_24k,window_ms,line\n";
    auto N=SoloReview::Start(3);
    Phase Previous=Phase::Idle;
    std::set<std::string> Heard;
    constexpr int Hz=120,Step=96000/Hz;
    Bed Mix(SoloReview::Length*96000);
    size_t End=0;
    for (int Tick=0;Tick<SoloReview::Length*Hz;++Tick)
    {
        const auto& V=N.Solo;
        if (V.Now!=Previous)
        {
            const size_t First=size_t(Tick)*Step;
            assert(First>=End && First%96==0);
            const auto Cue=Dialogue::Render(V,&Master,[&](Bed& Buffer,const Dialogue::Line& L)
            {
                const auto& D=All.at(L.Part.Id);
                assert(Heard.insert(L.Part.Id).second);
                assert(Dialogue::Overlay(Buffer,L,D.data(),D.size()));
                Log<<First/96+L.StartMs<<','<<int(V.Now)<<','<<L.Part.Id<<','
                   <<Dialogue::Actor(L.Part.Actor)<<','<<D.size()/2<<','<<Dialogue::Limit
                   <<",\""<<L.Part.Text<<"\"\n";
                return true;
            });
            End=First+Cue.size();
            assert(Cue.size()==96u*Foley::SpanMs(V) && End<=Mix.size());
            std::copy(Cue.begin(),Cue.end(),Mix.begin()+First);
            Previous=V.Now;
        }
        SoloReview::Next(N,3,Tick,Hz);
    }
    assert(N.Solo.Ready() && N.Solo.Pick==3 && N.Solo.Hits==3 && N.Solo.Shared && Heard.size()==14);
    assert(std::all_of(Mix.begin(),Mix.end(),[](int X){return std::abs(X)<32767;}));
    Pcm.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(Mix.size()*2));
    Pcm.close();Log.close();
    return Pcm && Log ? 0:1;
}
