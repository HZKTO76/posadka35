// №90. ./PardonLines [lines90.json] > pardon-lines.csv
#include "PardonTakes.h"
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
    using namespace PosadkaPardon;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit==Slot);
    static_assert(Cue(Phase::Clue,0,2,false,false,0).Silent);
    static_assert(Cue(Phase::Call,0,0,true,true,1).Silent);
    static_assert(Cue(Phase::Message,0,3,true,true,3).Silent);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    std::map<Text,int> Counts;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m90_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        ++Counts[Actor];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Counts.at("Utug")==10 && Counts.at("Tsarev")==12 && Counts.at("Ilya")==4 &&
           Counts.at("Officer")==3 && Counts.at("Gosha")==1 && Catalog.size()==30);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,roma86,rescue89,sample,heard,pick,start_ms,end_ms,key,speaker,source\n";
    PardonTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        const auto Row=[&](int From,int To,const Word& W,const char* Source)
        {
            std::cout<<Scene<<','<<V.Roma<<','<<V.Rescue<<','<<V.Sample<<','<<V.Heard<<','<<V.Pick<<','<<From<<','<<To<<','
                     <<W.Id<<','<<Dialogue::Actor(W.Actor)<<','<<Source<<'\n';
        };
        if (V.Waiting())
        {
            assert(!V.Parts() && !V.Audible());
            Row(0,Foley::SpanMs(V),Quiet,P==Phase::Scan ?
                (V.Sample==0 ? "car":V.Sample==1 ? "clock":"platform"):P==Phase::Review ? "penthouse":"square");
            ++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            using enum Voice;
            const Voice Expect=P==Phase::Call ? (I==0 || I==4 ? Tsarev:Ilya):P==Phase::Clue ? Tsarev:
                P==Phase::Message ? (V.Pick==1 && I<2 ? Tsarev:Utug):
                P==Phase::Trap ? (I==0 ? Gosha:I==2 ? Officer:Tsarev):I%2 ? Officer:Utug;
            assert(W.Actor==Expect);
            ++Speech;Seen.insert(Id);
            Row(I*Slot,(I+1)*Slot,W,PardonSource(Dialogue::Path(P,W.Actor,V.Pick,I)));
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
    assert(Seen.size()==Catalog.size() && Speech==416 && FX==136);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Pardon/lines90.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
