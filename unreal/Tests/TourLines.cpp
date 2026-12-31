// №62. ./TourLines [lines62.json] > tour-lines.csv
// В CSV есть отдельные окна штампа без реплик.
#include "TourTakes.h"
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
    using namespace PosadkaTour;
    using Text=std::string_view;
    if (argc>2) return 2;
    static_assert(Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[4]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m62_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos);
        assert(Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==7 && Totals[int(Voice::Utug)]==20 && Totals[int(Voice::Vika)]==8);

    std::set<Text> Seen;
    int Slots=0,Stamps=0;
    std::cout<<"phase,yard,reel,pick,slip,knock,start_ms,end_ms,key,speaker\n";
    TourTakes([&](const char* Scene,Take V)
    {
        const auto Prefix=[&]()
        {
            std::cout<<Scene<<','<<V.Yard<<','<<V.Reel<<','<<V.Pick<<','<<V.Slip<<','<<V.Knock<<',';
        };
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        if (V.Now==Phase::Stamp)
        {
            Prefix();
            std::cout<<0<<','<<Foley::SpanMs(V)<<",,\n";
            ++Stamps;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const auto& Original=Catalog.at(W.Id);
            assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            if (V.Now==Phase::Entry && I==1) assert(Text(W.Id)==(V.Yard ? "m62_yard":"m62_chrome"));
            if (V.Now==Phase::Phone && !I) assert(V.Reel && Text(W.Id)==(V.Yard ? "m62_wave":"m62_glint"));
            if (V.Pick==2) assert(W.Actor!=Voice::Tsarev);
            if (V.Now==Phase::Torn && I==1) assert(Text(W.Id)==(V.Pick==2 ? "m62_late":"m62_payback"));
            if (V.Now==Phase::Review && V.Pick==3 && I==1)
                assert(Text(W.Id)==(V.Knock ? "m62_track":"m62_hotel"));
            ++Slots;
            Seen.insert(W.Id);
            Prefix();
            std::cout<<I*Dialogue::Limit<<','<<(I+1)*Dialogue::Limit<<','<<W.Id<<','<<Dialogue::Actor(W.Actor)<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Dialogue::Limit));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            if (V.Now==Phase::Stamp) assert(!V.Audible() && V.OnBeat()==(std::abs(V.T-.9)<=.18+1.e-6));
        }
    });
    assert(Seen.size()==Catalog.size() && Slots==52 && Stamps==3);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Tour/lines62.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
