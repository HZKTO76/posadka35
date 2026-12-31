// №74. ./BackwaterLines [lines74.json] > backwater-lines.csv
#include "BackwaterTakes.h"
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
    using namespace PosadkaBackwater;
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
        assert(!Actor.empty() && Id.starts_with("m74_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Anton)]==5 && Totals[int(Voice::Utug)]==8 &&
           Totals[int(Voice::Tsarev)]==5);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,convoy,mechanic,side,last_call,pick,start_ms,end_ms,key,speaker,source\n";
    BackwaterTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const Text Id=W.Id;
            const char* Link="direct";
            if (W.Silent)
            {
                assert(Id.empty() && W.Actor==Voice::None && V.Now==Phase::Splash);
                assert(Text(W.Text)==(I==0 ? Deck:Wake).Text);
                Link=I==0 ? "deck_water":"wake_radio";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Radio=(V.Now==Phase::Entry && I==2) || (V.Now==Phase::After && !(I%2));
                const bool Friend=(V.Now==Phase::Entry && I==1) || (V.Now==Phase::Approach && !I) ||
                    (V.Now==Phase::After && I%2);
                const auto Role=Radio ? Voice::Tsarev:Friend ? Voice::Utug:Voice::Anton;
                assert(W.Actor==Role && Foley::Remote(W.Actor)==Radio);
                if (Radio) Link="radio";
                if (V.Now==Phase::Entry)
                {
                    if (!I) assert(Id=="m74_nose");
                    if (I==1) assert(Id==(V.Convoy ? "m74_seat":"m74_late"));
                    if (I==2) assert(Id==(V.Mechanic ? "m74_buoy":"m74_reeds"));
                }
                if (V.Now==Phase::Turn) assert(Id==(V.Right() ? "m74_gap":"m74_roofs"));
                if (V.Now==Phase::Approach) assert(Id==(I ? "m74_level":V.Mechanic ? "m74_lights":"m74_water"));
                if (V.Now==Phase::Final) assert(Id=="m74_deck");
                if (V.Now==Phase::After)
                {
                    if (!I) assert(Id=="m74_answer");
                    if (I==1) assert(Id==(V.Pick==1 ? "m74_fine":"m74_hurt"));
                    if (I==2) assert(Id==(V.Pick==1 ? "m74_boat":"m74_ring"));
                    if (I==3) assert(Id==(V.LastCall ? "m74_father":"m74_stay"));
                }
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Convoy<<','<<V.Mechanic<<','<<V.Side<<','<<V.LastCall<<','<<V.Pick<<','
                     <<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
            if (!V.Parts()) assert(!V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==37 && FX==8);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Backwater/lines74.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
