// №70. ./MidnightLines [lines70.json] > midnight-lines.csv
#include "MidnightTakes.h"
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
    using namespace PosadkaMidnight;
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
        assert(!Actor.empty() && Id.starts_with("m70_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Bpanchik)]==1 && Totals[int(Voice::Utug)]==15 && Totals[int(Voice::Tsarev)]==18);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,stub,told,warned,club,item,pick,sent,start_ms,end_ms,key,speaker,source\n";
    MidnightTakes([&](const char* Scene,Take V)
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
                assert(V.Now==Phase::Broadcast && !I);
                assert(Text(W.Text)==(V.Sent==3 ? RecordTone:Live).Text);
                Link=V.Sent==3 ? "record":"live";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Call=V.Now==Phase::Entry && I==3 && V.Told && V.Warned;
                assert((W.Actor==Voice::Bpanchik)==Call);
                if (Call) {assert(Id=="m70_loud");Link="handsfree";}
                if (V.Now==Phase::Entry && I==1) assert(Id==(V.Stub ? "m70_flight":"m70_planes"));
                if (V.Now==Phase::Inspect && V.Item==2 && I==1)
                    assert(Id==(V.Club==1 ? "m70_rent":"m70_club"));
                if (V.Now==Phase::Inspect && V.Item==2 && I==2)
                    assert(Id==(V.Club!=1 ? "m70_open":V.Warned ? "m70_sponsor":"m70_cash"));
                if (V.Now==Phase::Broadcast && I==1)
                    assert(Id==(V.Sent==2 ? "m70_help":V.Sent==3 ? "m70_message":"m70_radio"));
                if (V.Now==Phase::Broadcast && I==2)
                    assert(Id==(V.Pick==2 ? "m70_short":V.Club==1 ? "m70_hall":"m70_ours"));
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Stub<<','<<V.Told<<','<<V.Warned<<','<<V.Club<<','<<V.Item<<','<<V.Pick<<','
                     <<V.Sent<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<','<<Link<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Slot));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
            assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
            if (V.Now==Phase::Count && N*2==3*Hz) assert(V.Window() && !V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==123 && FX==18);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Midnight/lines70.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
