// №66. ./ScoreLines [lines66.json] > score-lines.csv
#include "ScoreTakes.h"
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
    using namespace PosadkaScore;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2400 && Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[4]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m66_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==2 && Totals[int(Voice::Utug)]==14 &&
        Totals[int(Voice::Anton)]==12);

    std::set<Text> Seen;
    int Speech=0,Silent=0;
    std::cout<<"phase,copy,waiver,seen,hit,pick,start_ms,end_ms,key,speaker\n";
    ScoreTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const Text Id=W.Id;
            if (V.Now==Phase::Entry && I==0)
                assert(Id==(V.Copy==1 ? "m66_voice":V.Copy==2 ? "m66_pocket":"m66_copy"));
            if (V.Now==Phase::Entry && I==2) assert(Id==(V.Waiver ? "m66_seal":"m66_sheet"));
            if (V.Now==Phase::Pass && I==2) assert(Id==(V.Seen&2 ? "m66_sent":"m66_show"));
            if (V.Now==Phase::Joint && I==2) assert(Id==(V.Seen&1 ? "m66_who":"m66_number"));
            if (V.Now==Phase::Miss) assert(Id=="m66_light");
            if (V.Now==Phase::Answer && !I) assert(Id==(V.Pick==1 ? "m66_call":"m66_down"));
            assert((W.Actor==Voice::Tsarev)==(V.Now==Phase::Answer && V.Pick==1 && I%2));
            if (V.Now==Phase::Sweep)
            {
                assert(W.Silent && W.Actor==Voice::None && Id.empty());
                ++Silent;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                ++Speech;
                Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Copy<<','<<V.Waiver<<','<<V.Seen<<','<<V.Hit<<','<<V.Pick<<','
                     <<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent);
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==49 && Silent==4);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Score/lines66.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
