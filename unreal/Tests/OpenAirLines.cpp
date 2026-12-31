// №48 «Сорванный куплет». Из unreal/ запустить OpenAirLines lines48.json crowd48.json > openair-lines.csv
#include "../Source/Posadka35/PosadkaOpenAirLines.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <sstream>
#include <iterator>

namespace
{
using namespace PosadkaOpenAir;
using Text=std::string_view;
using Dialogue::Actors;
using Dialogue::Limit;
struct Dub
{
    Text Actor,Words;
    bool operator==(const Dub&) const=default;
};
constexpr Text Phases[]={"Idle","Entrance","Choose","Check","Drop","Answer","Miss","Play","Offer","Review"};
constexpr int Seconds[]={0,6,2,4,2,6,2,8,6,2};
constexpr Text Who[]={"","ЦАРЁВ","УТЮГ","АНТОН","ЗАЛ"};
static_assert(std::size(Phases)==std::size(Seconds) && std::size(Phases)==int(Phase::Review)+1);

void Check(bool Ok)
{
    if (!Ok) throw std::runtime_error("OpenAirLines: line, timing or speaker mismatch");
}

using Catalog=std::map<Text,Dub>;
using Grid=std::set<std::tuple<int,int,Text>>;
void Inspect(int Hz,Take V,Catalog& Lines,Grid& Windows)
{
    for (int I=0;I<int(std::size(Phases));++I)
    {
        V.Cut(Phase(I));
        for (int F=0;F<Seconds[I]*Hz;++F)
        {
            V.T=double(F)/Hz;
            const int Slot=F/(2*Hz);
            const auto C=Dialogue::Select(V,Slot);
            Check(C.Role==V.Speaker() && Who[int(C.Role)]==V.Who());
            Check((C.Role==Voice::None)==(C.Key==nullptr));
            if (C.Role==Voice::None) continue;
            const Dub D{Actors[int(C.Role)],V.Line()};
            Check(!D.Words.empty() && D.Words.find_first_of("\r\n\t")==Text::npos);
            if (F%(2*Hz)==0)
            {
                Lines.emplace(C.Key,D);
                Windows.emplace(I,Slot*Limit,C.Key);
            }
            Check(Lines.at(C.Key)==D);
        }
        V.T=Seconds[I];
        if (V.Now==Phase::Miss || V.Now==Phase::Review || V.Now==Phase::Offer)
            Check(V.Speaker()==Voice::None);
    }
}

void Write(const char* Path,const Catalog& Lines,const Grid& Windows,bool Audience)
{
    std::ostringstream Out;
    Out<<"[\n";
    std::set<Text> Done;
    for (const auto& [I,Start,Key]:Windows)
    {
        const auto& D=Lines.at(Key);
        if ((D.Actor=="Crowd")!=Audience || !Done.insert(Key).second) continue;
        if (Done.size()>1) Out<<",\n";
        Out<<"  {\"key\": "<<std::quoted(Key)<<", \"speaker\": "<<std::quoted(D.Actor)
           <<", \"text\": "<<std::quoted(D.Words)<<", \"limit_ms\": "<<Limit<<"}";
    }
    Out<<"\n]\n";
    Check(Done.size()==(Audience ? 3u:26u));
    const auto Name=Audience ? "crowd48.json":"lines48.json";
    const std::string Sheet=std::string("Docs/Handoff/OpenAir/")+Name;
    std::ifstream Saved(Sheet);
    if (!Saved) Saved.open("unreal/"+Sheet);
    Check(Saved.good());
    const std::string Original(std::istreambuf_iterator<char>(Saved),{});
    Check(Original==Out.str());
    if (Path)
    {
        std::ofstream Copy(Path);
        Copy<<Out.str();
        Copy.close();
        Check(Copy.good());
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    Catalog Lines;
    Grid Windows;
    for (int Hz:{30,60,120}) for (int Prev:{1,2,3}) for (bool Saved:{false,true})
    {
        Reading B;
        B.Page=48;B.Choice[47]=Prev;B.CoinTake=Saved;
        Take V;
        V.Begin(B,{});
        Check(V.Now==Phase::Entrance && V.Tow==(Prev==3) && V.Single==(Prev==2) && V.Coin==Saved);
        Check(B.OptionsNow().Count()==(Saved ? 2:1));
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick) for (int Deal:{1,2})
        {
            V.Pick=Pick;V.Deal=Deal;
            Inspect(Hz,V,Lines,Windows);
        }
    }
    std::set<std::pair<Text,Text>> Unique;
    for (const auto& [Key,D]:Lines)
        Check(Key.starts_with("m48_") && Unique.emplace(D.Actor,D.Words).second);
    Check(Lines.size()==29 && Windows.size()==30);
    Write(argc==3 ? argv[1]:nullptr,Lines,Windows,false);
    Write(argc==3 ? argv[2]:nullptr,Lines,Windows,true);
    std::cout<<"phase,in_ms,out_ms,key,speaker\n";
    for (const auto& [I,Start,Key]:Windows)
        std::cout<<Phases[I]<<','<<Start<<','<<Start+Limit<<','<<Key<<','<<Lines.at(Key).Actor<<'\n';
}
