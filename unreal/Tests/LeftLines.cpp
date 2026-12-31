// №68. ./LeftLines [lines68.json] > left-lines.csv
#include "LeftTakes.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>

int main(int argc,char** argv)
{
    using namespace PosadkaLeft;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2400 && Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[5]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m68_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==22 && Totals[int(Voice::Utug)]==4);
    std::set<Text> Seen,Relays;
    int Speech=0,FX=0;
    std::cout<<"phase,told,result,input,match,bell,gate,pick,start_ms,end_ms,key,speaker,source\n";
    LeftTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const Text Id=W.Id;
            const char* Link="direct";
            if (W.Silent)
            {
                assert(Id.empty() && W.Actor==Voice::None && *W.Text);
                if (V.Now==Phase::Verse)
                {
                    assert(I==2 && V.Pick==3 && V.Bell!=V.Gate);
                    assert(Text(W.Text)==(V.Bell ? Chime:Doors).Text);
                    Link=V.Bell ? "bell":"doors";
                }
                else
                {
                    assert(V.Now==Phase::Reply && V.Pick!=2 && !I && Text(W.Text)==Roof.Text);
                    Link="roof";
                }
                ++FX;
            }
            else if (V.Now==Phase::Listen && !I)
            {
                assert(Id.starts_with("m67_") && Dialogue::Relay(W));
                const bool Correct=V.Playing==V.Match;
                assert((W.Actor==Voice::Utug)==Correct);
                assert(Id==(Correct ? (V.Result==1 ? "m67_reply":V.Result==2 ? "m67_thanks":"m67_gate"):
                    V.Playing==V.Match%3+1 ? "m67_line":"m67_cousin"));
                assert(Text(Stream(Id).Text)==W.Text);
                Link="monitor";Relays.insert(Id);
                ++Speech;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                if (V.Now==Phase::Entry && !I) assert(Id==(V.Told ? "m68_cover":"m68_lost"));
                if (V.Now==Phase::Reply && V.Pick==2 && I==3) assert(Id==(V.Told ? "m68_inside":"m68_afraid"));
                if (W.Actor==Voice::Utug)
                {
                    assert(V.Now==Phase::Reply && V.Pick==2);
                    Link="phone";
                }
                else assert(W.Actor==Voice::Tsarev);
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Told<<','<<V.Result<<','<<V.Playing<<','<<V.Match<<','<<V.Bell<<','<<V.Gate<<','
                     <<V.Pick<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
            if (V.Now==Phase::Beat && N*1000==Foley::PunchMs*Hz) assert(V.Window() && !V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Relays.size()==5 && Speech==51 && FX==5);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Left/lines68.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
