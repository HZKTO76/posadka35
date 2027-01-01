// №78. ./SpoolLines [lines78.json] > spool-lines.csv
#include "SpoolTakes.h"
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
    using namespace PosadkaSpool;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==2800 && Dialogue::Limit==2800);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[6]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m78_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Utug)]==9 && Totals[int(Voice::Tsarev)]==7 &&
        Totals[int(Voice::Engineer)]==2 && Totals[int(Voice::Dyusha)]==3 && Totals[int(Voice::Anton)]==3);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,recorded,engineer,caught,pick,start_ms,end_ms,key,speaker,source\n";
    SpoolTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        if (P==Phase::Listen)
        {
            assert(!V.Parts() && !V.Audible());
            std::cout<<Scene<<','<<V.Recorded<<','<<V.Engineer<<','<<V.Caught<<','<<V.Pick
                     <<",0,4000,,,crossing\n";
            ++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            const bool Deck=V.Pick==1 && V.Recorded;
            const bool Remote=(P==Phase::Source && I==1 && !Deck) || (P==Phase::After && I<2);
            const bool Anton=P==Phase::After && ((I<2 && Deck) || (I==1 && V.Pick==3));
            const bool Tsarev=(P==Phase::Entry && I!=1) || (P==Phase::Source && I==1 && Deck) ||
                (P==Phase::After && I==3);
            assert(W.Actor==(Anton ? Voice::Anton:Remote ? (V.Pick==3 ? Voice::Engineer:Voice::Dyusha):
                              Tsarev ? Voice::Tsarev:Voice::Utug));
            const char* Source=Anton ? "playback":Remote ? "handsfree":"direct";
            ++Speech;Seen.insert(Id);
            std::cout<<Scene<<','<<V.Recorded<<','<<V.Engineer<<','<<V.Caught<<','<<V.Pick<<','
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
    assert(Seen.size()==Catalog.size() && Speech==54 && FX==4);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Spool/lines78.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
