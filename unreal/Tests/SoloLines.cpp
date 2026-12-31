// №63. ./SoloLines [lines63.json] > solo-lines.csv
#include "SoloTakes.h"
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
    using namespace PosadkaSolo;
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
        assert(!Actor.empty() && Id.starts_with("m63_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==15 && Totals[int(Voice::Utug)]==15 && Totals[int(Voice::Victoria)]==2);

    std::set<Text> Seen;
    int Slots=0,Live=0;
    std::cout<<"phase,stub,told,pick,knock,assist,hits,shared,start_ms,end_ms,key,speaker\n";
    SoloTakes([&](const char* Scene,Take V)
    {
        const auto Prefix=[&]()
        {
            std::cout<<Scene<<','<<V.Stub<<','<<V.Told<<','<<V.Pick<<','<<V.Knock<<','<<V.Assist<<','
                     <<V.Hits<<','<<V.Shared<<',';
        };
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        if (V.Now==Phase::Live)
        {
            assert(!V.Parts());
            Prefix();
            std::cout<<0<<','<<Foley::SpanMs(V)<<",,\n";
            ++Live;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const Text Id=W.Id;
            const auto& Original=Catalog.at(Id);
            assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            if (V.Now==Phase::Entry && I==1)
                assert(Id==(V.Stub ? V.Told ? "m63_stub":"m63_late":V.Told ? "m63_ink":"m63_empty"));
            if (V.Now==Phase::Till && !I)
                assert(Id==(V.Pick==1 ? "m63_charge":V.Pick==2 ? "m63_free":"m63_refund"));
            if (V.Now==Phase::Count)
                assert(Id==(!I ? V.Knock ? "m63_knock":"m63_sign":
                    V.Assist ? "m63_guide":V.Pick==3 ? "m63_promise":"m63_decide"));
            if (V.Now==Phase::Miss)
                assert(Id==(V.Hits==0 ? "m63_early":V.Hits==1 ? "m63_middle":"m63_last"));
            if (V.Now==Phase::Verse)
                assert((W.Actor==Voice::Utug)==(V.Shared ? I%2==1:I==2));
            assert((W.Actor==Voice::Victoria)==(V.Now==Phase::Call && I>0));
            if (V.Now==Phase::Call && !I) assert(Id==(V.Shared ? "m63_both":"m63_wait"));
            ++Slots;
            Seen.insert(Id);
            Prefix();
            std::cout<<I*Dialogue::Limit<<','<<(I+1)*Dialogue::Limit<<','<<Id<<','<<Dialogue::Actor(W.Actor)<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=Foley::SpanMs(V)*Hz/1000;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(N*1000/(Hz*Dialogue::Limit));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
        }
    });
    assert(Seen.size()==Catalog.size() && Slots==59 && Live==6);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Solo/lines63.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
