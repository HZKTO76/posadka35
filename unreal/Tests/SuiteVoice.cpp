// №60. Исходный PCM16 24 кГц, игровые шумы и оба канала после наложения.
// SuiteVoice .../Voices [support.s16] сохраняет только 36,0–43,2 с плана 1.
#include "SuiteReview.h"
#include "SuiteTakes.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

int main(int argc,char** argv)
{
    if (argc!=2 && argc!=3) return 2;
    using namespace PosadkaSuite;
    using Stereo=std::vector<int16_t>;
    const auto Folder=std::filesystem::path(argv[1])/"60";
    std::set<std::string> Keys;
    int Calls=0,Knocks=0;
    const auto Mix=[&](Stereo& Bed,const Dialogue::Line& L)
    {
        const std::string Key=L.Part.Id;
        std::ifstream Input(Folder/(Key+".pcm"),std::ios::binary);
        assert(Input);
        const std::vector<uint8_t> Source(std::istreambuf_iterator<char>(Input),{});
        assert(!Source.empty() && Source.size()<=48*Dialogue::Limit);
        const auto Original=Bed;
        assert(Dialogue::Overlay(Bed,L,Source.data(),Source.size()));
        const auto A=Bed.begin()+96*L.StartMs;
        const auto B=A+96*Dialogue::Limit;
        assert(std::equal(Bed.begin(),A,Original.begin()) && std::equal(B,Bed.end(),Original.begin()+(B-Bed.begin())));
        assert(!std::equal(A,B,Original.begin()+96*L.StartMs));
        if (Key=="m60_knock")
        {
            assert(!L.StartMs && L.Part.Actor==Voice::Utug && Source.size()>900*48);
            assert(std::all_of(Source.begin(),Source.begin()+900*48,[](auto V){return V==0;}));
            assert(std::equal(Bed.begin(),Bed.begin()+900*96,Original.begin()));
            ++Knocks;
        }
        Keys.insert(Key);++Calls;
    };
    SuiteTakes([&](const char*,const Take& V)
    {
        const auto Track=Dialogue::Render(V,Mix);
        assert(Track.size()==size_t(V.Parts())*96*Dialogue::Limit);
        if (V.Pick==2 && V.InRoom()) assert(Track==Foley::Sound(V));
    });
    assert(Keys.size()==33 && Knocks==2);
    std::printf("Suite: %zu files, %d cues, %d takes with two untouched knocks\n",Keys.size(),Calls,Knocks);
    const auto Night=SuiteReview::At(1,36.);
    const auto& V=Night.Suite;
    assert(V.Now==Phase::Support && V.T==0. && V.Knocking());
    const auto Track=Dialogue::Render(V,Mix);
    assert(Track.size()==7200*96);
    if (argc==3)
    {
        std::ofstream Out(argv[2],std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Track.data()),std::streamsize(Track.size()*sizeof(int16_t)));
        Out.close();
        if (!Out) return 3;
    }
}
