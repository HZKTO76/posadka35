// №77. ./LotLines [lines77.json] > lot-lines.csv
#include "LotTakes.h"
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
    using namespace PosadkaLot;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2800 && Dialogue::Limit==2800);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[5]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m77_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Utug)]==8 && Totals[int(Voice::Tsarev)]==4 &&
        Totals[int(Voice::Vika)]==6 && Totals[int(Voice::Anton)]==2);

    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,public,family,muted,pick,start_ms,end_ms,key,speaker,source\n";
    LotTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const char* Source="direct";
            if (W.Silent)
            {
                assert(Id.empty() && W.Actor==Voice::None);
                if (P==Phase::Buzz) {assert(!I && Text(W.Text)==Vibrate.Text);Source="vibration";}
                else if (V.Pick==1) {assert(I==3 && Text(W.Text)==Broken.Text);Source="disconnect";}
                else {assert(V.Pick==2 && I==3 && Text(W.Text)==Lost.Text);Source="busy";}
                ++FX;
            }
            else
            {
                const auto& Original=Catalog.at(Id);
                assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
                const bool Vika=(P==Phase::Entry && I==2) || (P==Phase::Reveal && I<2) ||
                    (P==Phase::After && V.Pick==2 && !I);
                const bool Anton=P==Phase::After && V.Pick==1 && (I==1 || I==2);
                const bool Friend=(P==Phase::Entry && !I) || (P==Phase::Reveal && I==2) ||
                    (P==Phase::After && I==(V.Pick==1 ? 4:1));
                assert(W.Actor==(Vika ? Voice::Vika:Anton ? Voice::Anton:Friend ? Voice::Utug:Voice::Tsarev));
                if (Vika) Source="door";
                if (Anton) Source="phone";
                ++Speech;Seen.insert(Id);
            }
            std::cout<<Scene<<','<<V.Public<<','<<V.Family<<','<<V.Muted<<','<<V.Pick<<','
                     <<I*Slot<<','<<(I+1)*Slot<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<','
                     <<Source<<'\n';
        }
        for (int Hz:{30,60,120})
        {
            V.T=0.;
            for (int N=0;N<std::max(1,Foley::SpanMs(V)*Hz/1000);++N)
            {
                const Word Expected=V.Say(N*1000/(Hz*Slot));
                assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
                assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
                V.T+=1./Hz;
            }
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==31 && FX==5);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Lot/lines77.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
