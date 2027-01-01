// №91. ./DeskLines [lines91.json] > desk-lines.csv
#include "DeskTakes.h"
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
    using namespace PosadkaDesk;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit("m91_place")<Foley::ExampleMs);
    static_assert(Dialogue::Delay("m91_two")>Foley::SecondMs);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    std::map<Text,int> Counts;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m91_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit(Id)-300)*12);
        ++Counts[Actor];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit(Id)<<"}";
    }
    Script<<"\n]\n";
    assert(Counts.at("Utug")==14 && Counts.at("Tsarev")==5 && Counts.at("Prosecutor")==9 && Catalog.size()==28);
    std::set<Text> Seen;
    int Speech=0,FX=0,Replay=0;
    std::cout<<"phase,starlet29,roma86,called90,copy90,matched,pick,start_ms,end_ms,key,speaker,source\n";
    DeskTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        const auto Row=[&](int From,int To,const Word& W,const char* Source)
        {
            std::cout<<Scene<<','<<V.Starlet<<','<<V.Roma<<','<<V.Called<<','<<V.CopyHeld<<','<<V.Matched
                     <<','<<V.Pick<<','<<From<<','<<To<<','<<W.Id<<','<<Dialogue::Actor(W.Actor)<<','<<Source<<'\n';
        };
        if (V.Waiting())
        {
            assert(!V.Parts() && !V.Audible());
            Row(0,Foley::SpanMs(V),Quiet,"office");++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I] && !W.Silent);
            if (P==Phase::Copy)
            {
                const auto Prior=PosadkaPardon::Cue(PosadkaPardon::Phase::Call,3+I,1,false,false,0);
                assert(V.CopyHeld && !Catalog.contains(Id) && Text(W.Text)==Prior.Text && Id==Prior.Id);
                assert(W.Actor==(I==1 ? Voice::Tsarev:Voice::Ilya));
                Row(I*Slot,(I+1)*Slot,W,"replay90");++Replay;
                continue;
            }
            const auto& Original=Catalog.at(Id);
            assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            using enum Voice;
            const Voice Expect=P==Phase::Entry ? (I==1 || I==3 ? Utug:I==4 ? Tsarev:Prosecutor):
                P==Phase::Exit ? (I==0 ? Prosecutor:I==1 ? Tsarev:Utug):
                V.Pick==3 ? (I%2 ? Prosecutor:Utug):
                I==1 ? Prosecutor:I==2 ? (V.Pick==1 ? Tsarev:Prosecutor):Utug;
            assert(W.Actor==Expect);
            ++Speech;Seen.insert(Id);
            const int At=I*Slot+Dialogue::Delay(Id);
            Row(At,At+Dialogue::Limit(Id),W,W.Actor==Tsarev ? "wall":"direct");
        }
        for (int Hz:{30,60,120})
        {
            V.T=0.;
            for (int N=0;N<std::max(1,Foley::SpanMs(V)*Hz/1000);++N)
            {
                const Word Expected=V.Say(N*1000/(Hz*Slot));
                assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
                assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
                const int Local=N%(3*Hz);
                const int Begin=Dialogue::Delay(Expected.Id),End=Begin+Dialogue::Limit(Expected.Id);
                const bool Speaking=!Expected.Silent && Local*1000>=Begin*Hz && Local*1000<End*Hz;
                assert(V.Talking()==Speaking);
                V.T+=1./Hz;
            }
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==352 && FX==92 && Replay==12);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Desk/lines91.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
