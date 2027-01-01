// №82. ./GiftLines [lines82.json] > gift-lines.csv
#include "GiftTakes.h"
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
    using namespace PosadkaGift;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit==Slot);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Utug=0,Tsarev=0,Roma=0,Batya=0;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m82_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        Utug+=Actor=="Utug";Tsarev+=Actor=="Tsarev";Roma+=Actor=="Roma";Batya+=Actor=="Batya";
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Utug==9 && Tsarev==6 && Roma==6 && Batya==3 && Catalog.size()==24);
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,road,tape,sample,matched,pick,start_ms,end_ms,key,speaker,source\n";
    GiftTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        const auto Row=[&](int From,int To,const Word& W,const char* Source)
        {
            std::cout<<Scene<<','<<V.Road<<','<<V.Tape<<','<<V.Sample<<','<<V.Matched<<','<<V.Pick<<','<<From<<','<<To<<','
                     <<W.Id<<','<<Dialogue::Actor(W.Actor)<<','<<Source<<'\n';
        };
        if (P==Phase::Listen)
        {
            assert(!V.Parts() && !V.Audible());
            Row(0,Foley::SpanMs(V),Quiet,"loop");
            ++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            const Voice Expected=P==Phase::Entry ? (I==0 ? Voice::Utug:I==2 ? Voice::Batya:Voice::Tsarev):
                P==Phase::Source ? (I==0 ? Voice::Utug:I==2 ? Voice::Batya:V.Pick==2 ? Voice::Tsarev:Voice::Roma):
                I==0 ? (V.Matched ? Voice::Utug:Voice::Tsarev):I==1 ? (V.Pick==2 ? Voice::Utug:Voice::Roma):
                I==2 ? Voice::Batya:Voice::Tsarev;
            assert(W.Actor==Expected);
            ++Speech;Seen.insert(Id);
            Row(I*Slot,(I+1)*Slot,W,W.Actor==Voice::Batya ? "shutter":W.Actor==Voice::Roma ? "phone":"direct");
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
    assert(Seen.size()==Catalog.size() && Speech==68 && FX==4);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Gift/lines82.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
