// №49. ./ContractLines [lines49.json] > contract-lines.csv
// Без аргумента сверяет заказ с Docs/Handoff/Contract/lines49.json.
#include "../Source/Posadka35/PosadkaContractLines.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

namespace
{
using namespace PosadkaContract;
using namespace PosadkaContract::Dialogue;
using Pcm=std::vector<int16_t>;
using Text=std::string_view;
using Tape=std::vector<uint8_t>;
constexpr Text Names[]={"Idle","Entry","Desk","Read","Case","Tape","Stamp","Miss","Seal","Choose","Answer","Review"};
constexpr int Seconds[]={0,6,0,4,4,4,4,2,4,0,10,2};
constexpr int Span=96*Limit;
static_assert(std::size(Names)==std::size(Seconds) && std::size(Names)==int(Phase::Review)+1);
std::map<Text,std::pair<Text,Text>> Dubs;
std::set<std::tuple<int,int,Text>> Windows;

void CheckSlots(Take V)
{
    for (int Hz:{30,60,120}) for (int F=0;F<Seconds[int(V.Now)]*Hz;++F)
    {
        V.T=double(F)/Hz;
        const int Slot=F/(Hz*2);
        const auto C=Select(V,Slot);
        assert(V.Part()==Slot && V.Speaker()==C.Role);
        assert((!C.Key)==(C.Role==Voice::None));
        if (!C.Key) continue;
        const Text Name=Concert::Actors[int(Actor(C.Role))];
        const auto D=std::make_pair(Name,Text(V.Line()));
        assert(!D.second.empty() && D.second.find_first_of("\r\n\t")==Text::npos);
        if (F%(Hz*2)==0)
        {
            Windows.emplace(int(V.Now),Slot*Limit,C.Key);
            Dubs.emplace(C.Key,D);
        }
        assert(Dubs.at(C.Key)==D);
        if (C.Role==Voice::Playback)
        {
            PosadkaOpenAir::Take Previous;
            Previous.Deal=1;Previous.Now=PosadkaOpenAir::Phase::Review;
            assert(V.Public && Text(C.Key)==Concert::Select(Previous,0).Key && D.second==Previous.Line());
        }
    }
}

// В памяти только короткий двуполярный импульс. Начало и конец
// двухсекундного клипа позволяют проверить границы соседних реплик.
Tape Probe(int Ms)
{
    Tape Bytes(Ms*48);
    for (int I=0;I<256;++I) Bytes[1041+I*2]=(I/6)%2 ? 64:192;
    return Bytes;
}

void VerifyMix(Take V)
{
    const auto Bed=Foley::Sound(V);
    assert(Bed.size()==size_t(Seconds[int(V.Now)])*96000 && V.Audible()==!Bed.empty());
    const auto Dry=Render(V,[](Pcm&,const Line&){return false;});
    assert(Dry==Bed);
    const auto Bad=Render(V,[](Pcm& Track,const Line& L)
    {
        const Tape Empty(4800);
        return Overlay(Track,L,Empty.data(),Empty.size());
    });
    assert(Bad==Bed);
    for (int Parity:{0,1})
    {
        const Tape Bytes=Probe(Parity ? 100:Limit);
        bool Seen[5]{};
        const auto Mixed=Render(V,[&](Pcm& Track,const Line& L)
        {
            const int Slot=L.StartMs/Limit;
            assert(Slot>=0 && Slot<5 && !Seen[Slot]);
            Seen[Slot]=true;
            assert(Text(L.Text)==Dubs.at(L.Part.Key).second);
            if (Slot%2!=Parity) return false;
            return Overlay(Track,L,Bytes.data(),Bytes.size());
        });
        for (int I=0;I<Seconds[int(V.Now)]/2;++I)
        {
            V.T=I*2.;
            assert(Seen[I]==(V.Speaker()!=Voice::None));
            const int Begin=I*Span;
            const bool Audible=Seen[I] && I%2==Parity;
            const int Stop=Begin+(Audible ? int(Bytes.size())*2:0);
            assert(std::equal(Mixed.begin()+Stop,Mixed.begin()+Begin+Span,Bed.begin()+Stop));
            if (!Audible) continue;
            assert(Mixed[Begin]==Bed[Begin] && Mixed[Stop-1]==Bed[Stop-1]);
            const int N=Begin+1040*2;
            const int Room=int(Bed[N])*(4800-1040)/4800;
            const int Peak=Room-int(Mixed[N]);
            const int Direct=V.Speaker()==Voice::Tsarev ? 60:55;
            if (V.Speaker()==Voice::Playback) assert(Peak>1500 && Peak<16384*60/100);
            else assert(Peak==16384*Direct/100);
        }
    }
}

void Unavailable()
{
    Take V;V.Now=Phase::Tape;
    const auto Clean=Render(V,[](Pcm&,const Line&){assert(false);return false;});
    assert(Clean==Foley::Sound(V));
    V.Public=true;
    const Line L{Select(V,0),0,V.Line()};
    Pcm Copy=Clean;
    auto Data=Probe(2001);
    for (size_t Bytes:{size_t(4798),size_t(4801),size_t(Limit*48+2)})
        assert(!Overlay(Copy,L,Data.data(),Bytes));
    std::copy_n("RIFF",4,Data.begin());
    assert(!Overlay(Copy,L,Data.data(),4800) && Copy==Clean);
    V.Now=Phase::Stamp;
    for (int Hz:{30,60,120})
    {
        V.Cut(Phase::Stamp);
        for (int I=0;I<4*Hz;++I)
        {
            if (I==2*Hz) assert(V.Window());
            if (I==5*Hz/2) assert(V.Marked && !V.Window() && V.Speaker()==Voice::None);
            V.Advance(1./Hz,0,I==2*Hz);
        }
        assert(V.Now==Phase::Seal && V.Stamped);
    }
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    Unavailable();
    for (bool Public:{false,true}) for (int Pick=1;Pick<=(Public ? 3:2);++Pick)
    for (bool Stamped:{false,true}) for (int I=0;I<int(std::size(Names));++I)
    {
        Take V;V.Cut(Phase(I));V.Public=Public;V.Stamped=Stamped;V.Pick=Pick;
        if (V.Now==Phase::Tape && !Public) continue;
        CheckSlots(V);
        if (Public) VerifyMix(V);
    }
    assert(Dubs.size()==25 && Windows.size()==25 && Dubs.contains("m48_both"));
    std::ostringstream Sheet;
    Sheet<<"[\n";
    std::set<std::pair<Text,Text>> Unique;
    std::cout<<"phase,in_ms,out_ms,key,speaker\n";
    for (const auto& [I,Start,Key]:Windows)
    {
        const auto& [Name,Words]=Dubs.at(Key);
        std::cout<<Names[I]<<','<<Start<<','<<Start+Limit<<','<<Key<<','<<Name<<'\n';
        if (Key=="m48_both") continue;
        assert(Key.starts_with("m49_") && Unique.emplace(Name,Words).second);
        if (Unique.size()>1) Sheet<<",\n";
        Sheet<<"  {\"key\": "<<std::quoted(Key)<<", \"speaker\": "<<std::quoted(Name)
             <<", \"text\": "<<std::quoted(Words)<<", \"limit_ms\": "<<Limit<<"}";
    }
    Sheet<<"\n]\n";
    if (argc==2)
    {
        std::ofstream Out(argv[1]);
        Out<<Sheet.str();
        Out.close();
        return Out.good() ? 0:1;
    }
    const std::string Name="Docs/Handoff/Contract/lines49.json";
    std::ifstream Saved(Name);
    if (!Saved) Saved.open("unreal/"+Name);
    const std::string Original(std::istreambuf_iterator<char>(Saved),{});
    return Original==Sheet.str() ? 0:1;
}
