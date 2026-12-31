// №73. ./ApronLines [lines73.json] > apron-lines.csv
#include "ApronTakes.h"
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
    using namespace PosadkaApron;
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
        assert(!Actor.empty() && Id.starts_with("m73_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Bpanchik)]==7 && Totals[int(Voice::Utug)]==6 &&
           Totals[int(Voice::Tsarev)]==11);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,city,tape,warned,notice,mechanic,mute,wrong,side,pick,start_ms,end_ms,key,speaker,source\n";
    ApronTakes([&](const char* Scene,Take V)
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
                const bool Click=V.Now==Phase::Cut,Shots=V.Now==Phase::Call;
                assert((Click && !I) || (Shots && I==1) || (V.Now==Phase::After && I==3));
                assert(Text(W.Text)==(Click ? StopMusic:Shots ? Gunfire:WindCue).Text);
                Link=Click ? "button":Shots ? "burst":"fence";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Friend=(V.Now==Phase::Cut && I==2) || (V.Now==Phase::Call && I==3) ||
                    (V.Now==Phase::After && I==1);
                const bool Crew=(V.Now==Phase::Entry && I!=1) || (V.Now==Phase::Cut && I==1) ||
                    (V.Now==Phase::Call && I==0);
                const auto Role=Friend ? Voice::Utug:Crew ? Voice::Bpanchik:Voice::Tsarev;
                assert(W.Actor==Role && Foley::Remote(W.Actor)==(Friend || Crew));
                if (Friend || Crew) Link="radio";
                if (V.Now==Phase::Entry)
                {
                    if (!I) assert(Id==(V.Warned ? "m73_warned":"m73_wings"));
                    if (I==1) assert(Id==(V.Mechanic ? "m73_saved":"m73_lost"));
                    if (I==2) assert(Id=="m73_off");
                }
                if (V.Now==Phase::Cut)
                {
                    if (I==1) assert(Id==(V.Mute==1 ? "m73_father":"m73_broken"));
                    if (I==2) assert(Id==(V.Mechanic ? "m73_left":"m73_right"));
                }
                if (V.Now==Phase::Call && !I) assert(Id==(V.City ? "m73_team":"m73_crowd"));
                if (V.Now==Phase::After)
                {
                    if (!I) assert(Id==(V.Pick==2 ? (V.Notice==1 ? "m73_air":"m73_chat"):V.City ? "m73_crew":"m73_dad"));
                    if (I==1) assert(Id==(V.Pick==2 ? "m73_early":V.City ? "m73_clear":"m73_back"));
                    if (I==2) assert(Id==(V.Mute==1 ? "m73_record":"m73_empty"));
                    if (I==4) assert(Id==(V.Tape ? "m73_tape":"m73_backhere"));
                }
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.City<<','<<V.Tape<<','<<V.Warned<<','<<V.Notice<<','<<V.Mechanic<<','
                     <<V.Mute<<','<<V.WasWrong<<','<<V.Side<<','<<V.Pick<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','
                     <<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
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
    assert(Seen.size()==Catalog.size() && Speech==58 && FX==14);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Apron/lines73.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
