// №72. ./CargoLines [lines72.json] > cargo-lines.csv
#include "CargoTakes.h"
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
    using namespace PosadkaCargo;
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
        assert(!Actor.empty() && Id.starts_with("m72_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Bpanchik)]==4 && Totals[int(Voice::Utug)]==10 &&
           Totals[int(Voice::Tsarev)]==6 && Totals[int(Voice::Anton)]==5);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,city,tape,warned,stub,tuned,strap,mask,side,pick,start_ms,end_ms,key,speaker,source\n";
    CargoTakes([&](const char* Scene,Take V)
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
                const bool Cover=V.Now==Phase::Close;
                assert((Cover && I==0) || (V.Now==Phase::After && I==1));
                assert(Text(W.Text)==(Cover ? Lid:ShotNoise).Text);
                Link=Cover ? "lid":"shot";
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Car=(V.Now==Phase::Entry && I==0) || (V.Now==Phase::Alarm && I==1) ||
                    (V.Now==Phase::After && I==5);
                const bool Apron=(V.Now==Phase::Alarm || V.Now==Phase::After) && I==2;
                const bool InHangar=(V.Now==Phase::Entry && I==2) || (V.Now==Phase::Close && I==2) ||
                    (V.Now==Phase::Alarm && !I) || (V.Now==Phase::After && I==3);
                const auto Role=Car ? Voice::Tsarev:Apron ? Voice::Bpanchik:InHangar ? Voice::Anton:Voice::Utug;
                assert(W.Actor==Role && Foley::Remote(W.Actor)==(Car || Apron));
                if (Car || Apron) Link="radio";
                if (V.Now==Phase::Entry)
                {
                    if (!I) assert(Id==(V.Tape ? "m72_tape":"m72_alone"));
                    if (I==1) assert(Id==(V.Tape ? "m72_saved":"m72_sure"));
                    if (I==2) assert(Id==(V.Warned ? "m72_help":"m72_send"));
                }
                if (V.Now==Phase::Close && I==1) assert(Id==(V.Strap==1 ? "m72_give":"m72_pier"));
                if (V.Now==Phase::Alarm && I==1) assert(Id==(V.City ? "m72_crew":"m72_motor"));
                if (V.Now==Phase::After)
                {
                    if (!I) assert(Id==(V.Pick==2 ? "m72_late":V.Stub ? "m72_number":V.Tuned ? "m72_band":"m72_shout"));
                    if (I==2) assert(Id==(V.Pick==2 ? "m72_lost":V.Strap==1 ? "m72_out":"m72_clear"));
                    if (I==5) assert(Id==(V.City ? "m72_turn":"m72_family"));
                }
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.City<<','<<V.Tape<<','<<V.Warned<<','<<V.Stub<<','<<V.Tuned<<','
                     <<V.Strap<<','<<V.Mask<<','<<V.Side<<','<<V.Pick<<','<<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','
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
    assert(Seen.size()==Catalog.size() && Speech==66 && FX==10);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Cargo/lines72.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
