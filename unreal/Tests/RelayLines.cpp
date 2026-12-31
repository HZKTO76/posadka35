// №71. ./RelayLines [lines71.json] > relay-lines.csv
#include "RelayTakes.h"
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
    using namespace PosadkaRelay;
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
        assert(!Actor.empty() && Id.starts_with("m71_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Bpanchik)]==2 && Totals[int(Voice::Utug)]==14 &&
           Totals[int(Voice::Tsarev)]==6 && Totals[int(Voice::Anton)]==6);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,city,told,warned,notice,stub,code,band,assisted,pick,start_ms,end_ms,key,speaker,source\n";
    RelayTakes([&](const char* Scene,Take V)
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
                assert(V.Now==Phase::Answer && !I);
                assert(Text(W.Text)==(V.Pick==1 ? Call:Tape).Text);
                Link=V.Pick==1 ? "transmit":"record";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Dispatcher=V.Now==Phase::Find ? (I==1 || I==3 || I==4):
                    V.Now==Phase::Answer && (I==2 || (I==4 && V.Pick==1));
                const bool Verse=V.Now==Phase::Answer && V.Pick==2 && (I==3 || I==4);
                assert((W.Actor==Voice::Anton)==Dispatcher);
                assert((W.Actor==Voice::Bpanchik)==Verse);
                if (Dispatcher || Verse) Link="radio";
                if (Verse) assert(Id==(I==3 ? "m71_rust":"m71_verse"));
                if (V.Now==Phase::Entry && I==1)
                    assert(Id==(V.City ? (V.Warned ? "m71_promise":"m71_hall"):
                        V.Notice==2 ? "m71_pin":V.Notice==1 ? "m71_dad":"m71_radio"));
                if (V.Now==Phase::Entry && I==2) assert(Id==(V.Told ? "m71_warned":"m71_truth"));
                if (V.Now==Phase::Find && !I)
                    assert(Id==(V.Assisted ? "m71_assist":V.Stub ? "m71_seat":"m71_here"));
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.City<<','<<V.Told<<','<<V.Warned<<','<<V.Notice<<','<<V.Stub<<','<<V.Code<<','
                     <<V.Band<<','<<V.Assisted<<','<<V.Pick<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','
                     <<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
            if (V.Now==Phase::Listen && N*10==18*Hz) assert(V.Window()==(V.Band==V.Code) && !V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==71 && FX==2);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Relay/lines71.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
