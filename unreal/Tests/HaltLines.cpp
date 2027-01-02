// №79. ./HaltLines [lines79.json] > halt-lines.csv
#include "HaltTakes.h"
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
    using namespace PosadkaHalt;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit==Slot);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Utug=0,Tsarev=0;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m79_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        Utug+=Actor=="Utug";Tsarev+=Actor=="Tsarev";
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Utug==8 && Tsarev==10 && Catalog.size()==size_t(Utug+Tsarev));
    std::set<Text> Seen;
    int Speech=0,FX=0;
    std::cout<<"phase,called,caught,pick,start_ms,end_ms,key,speaker,source\n";
    HaltTakes([&](const char* Scene,Take V,std::initializer_list<Text> Keys)
    {
        const auto P=V.Now;
        assert(V.Say(-1).Silent && V.Say(V.Parts()).Silent && int(Keys.size())==V.Parts());
        const auto Row=[&](int From,int To,const Word& W,const char* Source)
        {
            std::cout<<Scene<<','<<V.Called<<','<<V.Caught<<','<<V.Pick<<','<<From<<','<<To<<','
                     <<W.Id<<','<<Dialogue::Actor(W.Actor)<<','<<Source<<'\n';
        };
        if (P==Phase::Lift || P==Phase::Listen)
        {
            assert(!V.Parts() && !V.Audible());
            const bool Porch=P==Phase::Listen && V.Pick==1;
            assert(Foley::SpanMs(V)==(Porch ? 6500:3600));
            Row(0,Foley::SpanMs(V),Quiet,P==Phase::Lift ? "lift":Porch ? "door_steps":V.Pick==3 ? "palm":"room");
            ++FX;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const Word W=V.Say(I);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            const bool Left=P==Phase::Entry ? I==1:P==Phase::Source ? I!=1:I==2 || (!I && V.Pick==3);
            assert(W.Actor==(Left ? Voice::Utug:Voice::Tsarev));
            ++Speech;Seen.insert(Id);
            Row(I*Slot,(I+1)*Slot,W,"direct");
        }
        for (int Hz:{30,60,120})
        {
            V.Cut(P);
            const int Frames=std::max(1,Foley::SpanMs(V)*Hz/1000);
            for (int N=0;N<Frames;++N)
            {
                const Word Expected=V.Say(N*1000/(Hz*Slot));
                assert(Text(V.Say().Id)==Expected.Id && V.Say().Actor==Expected.Actor);
                assert(V.Audible()==!Expected.Silent && Text(V.Say().Text)==Expected.Text);
                if (P==Phase::Listen)
                {
                    assert(V.Now==Phase::Listen);
                    V.Advance(1./Hz,0,false);
                }
                else V.T+=1./Hz;
            }
            if (P==Phase::Listen) assert(V.Now==Phase::After && V.T==0. && V.Audible());
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==36 && FX==5);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Halt/lines79.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
