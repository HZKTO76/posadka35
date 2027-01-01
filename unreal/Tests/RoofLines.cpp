// №86. ./RoofLines [lines86.json] > roof-lines.csv
#include "RoofTakes.h"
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
    using namespace PosadkaRoof;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit==Slot);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Utug=0,Tsarev=0,Gosha=0,LugMug=0,Roma=0;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m86_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        Utug+=Actor=="Utug";Tsarev+=Actor=="Tsarev";Gosha+=Actor=="Gosha";
        LugMug+=Actor=="LugMug";Roma+=Actor=="Roma";
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Utug==9 && Tsarev==8 && Gosha==4 && LugMug==4 && Roma==4 && Catalog.size()==29);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,signal85,matched,pick,start_ms,end_ms,key,speaker,source\n";
    RoofTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        const auto Row=[&](int From,int To,const Word& W,const char* Source)
        {
            std::cout<<Scene<<','<<V.Signal<<','<<V.Matched<<','<<V.Pick<<','<<From<<','<<To<<','
                     <<W.Id<<','<<Dialogue::Actor(W.Actor)<<','<<Source<<'\n';
        };
        if (P==Phase::Listen)
        {
            assert(!V.Parts() && !V.Audible());
            Row(0,Foley::SpanMs(V),Quiet,"hatch");
            ++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            const Voice Expected=P==Phase::Entry ?
                (I==1 || I==3 ? Voice::Gosha:I==2 ? Voice::LugMug:
                 I==4 || (!I && V.Partner) ? Voice::Utug:Voice::Tsarev):
                P==Phase::After ? (I==1 ? Voice::Gosha:I==3 ? Voice::Utug:
                 I==2 && !V.Matched ? Voice::Tsarev:Voice::LugMug):
                I==0 || I==3 ? Voice::Roma:I==4 || (I==1 && V.Partner) ? Voice::Utug:Voice::Tsarev;
            assert(W.Actor==Expected);
            ++Speech;Seen.insert(Id);
            Row(I*Slot,(I+1)*Slot,W,W.Actor==Voice::Roma ? "phone":Dialogue::Distant(W.Actor) ? "parapet":"direct");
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
    assert(Seen.size()==Catalog.size() && Speech==156 && FX==4);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Roof/lines86.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
