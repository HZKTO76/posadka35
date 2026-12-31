// №69. ./AirliftLines [lines69.json] > airlift-lines.csv
#include "AirliftTakes.h"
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
    using namespace PosadkaAirlift;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2400 && Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[3]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m69_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Bpanchik)]==17 && Totals[int(Voice::Utug)]==17);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,memory,code,copy,assist,told,rent,pick,start_ms,end_ms,key,speaker,source\n";
    AirliftTakes([&](const char* Scene,Take V)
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
                assert(V.Now==Phase::Proof && !I);
                assert(Text(W.Text)==(V.Copy ? Punch:Paper).Text);
                Link=V.Copy ? "stamp":"return";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                if (V.Now==Phase::Board && !I)
                    assert(Id==(V.Memory==0 ? "m69_roof":V.Memory==1 ? "m69_call":V.Memory==2 ? "m69_bell":"m69_gate"));
                if (V.Now==Phase::Ride && !I)
                    assert(Id==(V.Code==1 ? "m69_debt":V.Code==2 ? "m69_prize":"m69_shop"));
                if (V.Now==Phase::Proof && I==1) assert(Id==(V.Copy ? "m69_stamp":"m69_blank"));
                if (V.Now==Phase::Answer && V.Pick==1)
                {
                    if (!I) assert(Id==(V.Copy ? "m69_paper":"m69_word"));
                    if (I==3) assert(Id==(V.Told ? "m69_yes":"m69_no"));
                    if (I==4) assert(Id==(V.Rent ? "m69_rent":"m69_club"));
                }
                if (V.Now==Phase::Answer && V.Pick==2)
                {
                    if (!I) assert(Id==(V.Copy ? "m69_pocket":"m69_wind"));
                    if (I==4) assert(Id==(V.Told ? "m69_together":"m69_later"));
                }
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Memory<<','<<V.Code<<','<<V.Copy<<','<<V.Assist<<','<<V.Told<<','<<V.Rent<<','
                     <<V.Pick<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
            if (V.Now==Phase::Sweep && N*2==(2*V.Code-1)*Hz) assert(V.Window() && !V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==92 && FX==3);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Airlift/lines69.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
