// №60. ./SuiteLines [lines60.json] > suite-lines.csv
// В JSON актёрам уходят только произносимые реплики. CSV хранит также переписку.
#include "SuiteTakes.h"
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
    using namespace PosadkaSuite;
    using Text=std::string_view;
    if (argc>2) return 2;
    static_assert(Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[4]{},Messages=0,Spoken=0;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m60_") && !Speech.empty());
        assert(Speech.find_first_of("\r\n\t")==Text::npos);
        assert(Catalog.emplace(Id,W).second);
        assert(W.Silent==Id.starts_with("m60_msg_"));
        if (W.Silent) {++Messages;continue;}
        ++Totals[int(W.Actor)];
        if (Spoken++) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==14 && Totals[int(Voice::Utug)]==12 && Totals[int(Voice::Vika)]==7);
    assert(Messages==14 && Spoken==33);

    std::set<Text> Seen;
    std::cout<<"phase,club,utug,pick,helped,echo,start_ms,end_ms,key,speaker,silent\n";
    SuiteTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const auto& Original=Catalog.at(W.Id);
            assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            assert(W.Silent==(V.Pick==2 && V.InRoom()));
            if (V.Now==Phase::Support && V.Helped && I==1)
                assert(Text(W.Id).ends_with("_ward")==V.Echo);
            Seen.insert(W.Id);
            std::cout<<Scene<<','<<V.Club<<','<<V.Utug<<','<<V.Pick<<','<<V.Helped<<','<<V.Echo<<','
                     <<I*Dialogue::Limit<<','<<(I+1)*Dialogue::Limit<<','<<W.Id<<','
                     <<Dialogue::Actor(W.Actor)<<','<<W.Silent<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=V.Parts()*12*Hz/5;++N)
        {
            V.T=double(N)/Hz;
            const auto Expected=V.Say(5*N/(12*Hz));
            assert(Text(V.Say().Id)==Expected.Id && V.Say().Silent==Expected.Silent);
        }
    });
    assert(Seen.size()==Catalog.size());
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Suite/lines60.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
