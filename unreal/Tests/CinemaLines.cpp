// №64. ./CinemaLines [lines64.json] > cinema-lines.csv
#include "CinemaTakes.h"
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
    using namespace PosadkaCinema;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2400 && Dialogue::Limit(Voice::Mayor)==1500);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[5]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m64_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit(W.Actor)<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==10 && Totals[int(Voice::Utug)]==10 &&
        Totals[int(Voice::Victoria)]==4 && Totals[int(Voice::Mayor)]==1);

    std::set<Text> Seen;
    int Speech=0,Silent=0,Mayor=0;
    std::cout<<"phase,sale,shared,utug,seen,hit,pick,start_ms,end_ms,key,speaker\n";
    CinemaTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const Text Id=W.Id;
            if (V.Now==Phase::Entry && !I)
                assert(Id==(V.Sale==3 ? "m64_console":V.Sale==1 ? (V.Shared ? "m64_fund":"m64_tickets"):
                    V.Shared ? "m64_hum":"m64_wire"));
            if (V.Now==Phase::Play)
            {
                const bool Heard=I==1 && (V.Friend ? bool(V.Seen&1):V.Hit);
                assert(W.Silent==!Heard && Id==(Heard ? "m64_pier":""));
                if (Heard) ++Mayor;
            }
            if (V.Now==Phase::Found && !I)
                assert(Id==(V.Friend ? (V.Seen&1 ? "m64_mirror_late":"m64_mirror"):
                    V.Seen&2 ? "m64_match":"m64_envelope"));
            if (V.Now==Phase::Miss) assert(Id==(V.Friend ? "m64_glare":"m64_loud"));
            if (V.Now==Phase::Export && !I)
                assert(Id==(V.Pick==1 ? "m64_cut":V.Pick==2 ? "m64_whole":"m64_time"));
            if (W.Silent)
            {
                assert(V.Now==Phase::Play && W.Actor==Voice::None && Id.empty());
                ++Silent;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                ++Speech;
                Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Sale<<','<<V.Shared<<','<<V.Friend<<','<<V.Seen<<','<<V.Hit<<','
                     <<V.Pick<<','<<I*Slot<<','<<I*Slot+Dialogue::Limit(W.Actor)<<','<<Id<<','
                     <<Dialogue::Actor(W.Actor)<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const bool InPause=V.Now==Phase::Play && N*1000>=Hz*3900;
            const auto Expected=V.Say(InPause ? -1:N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent);
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==38 && Silent==12 && Mayor==4);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Cinema/lines64.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
