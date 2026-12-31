// №52. ./AdvanceLines [lines52.json] > advance-lines.csv
// Без аргумента сверяет заказ с Docs/Handoff/Advance/lines52.json.
#include "../Source/Posadka35/PosadkaAdvanceLines.h"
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
using namespace PosadkaAdvance;
using namespace PosadkaAdvance::Dialogue;
using Pcm=std::vector<int16_t>;
using Text=std::string_view;
using Tape=std::vector<uint8_t>;
constexpr Text Names[]={"Idle","Entry","Bench","Inspect","Choose","Tune","Trial","Live","Answer","Review"};
constexpr int Seconds[]={0,6,0,4,0,0,4,6,6,4};
constexpr int Span=96*Limit;
static_assert(std::size(Names)==std::size(Seconds) && std::size(Names)==int(Phase::Review)+1);
std::map<Text,std::pair<Text,Text>> Dubs;
std::set<std::tuple<int,int,Text>> Windows;
std::set<Text> Checked;

void CheckSlots(Take V)
{
    for (int Hz:{30,60,120}) for (int F=0;F<Seconds[int(V.Now)]*Hz;++F)
    {
        V.T=double(F)/Hz;
        const int Slot=F/(2*Hz);
        assert(V.Part()==Slot);
        const bool Silent=(V.Now==Phase::Trial || V.Now==Phase::Live) && !Slot;
        const Text Key=V.Key(),Name=Actor(V.Speaker());
        assert(Name.empty()==Silent && Key.empty()==Silent);
        if (Silent) continue;
        const auto D=std::make_pair(Name,Text(V.Line()));
        assert(!D.second.empty() && D.second.find_first_of("\r\n\t")==Text::npos);
        if (F%(Hz*2)==0)
        {
            Windows.emplace(int(V.Now),Slot*Limit,Key);
            Dubs.emplace(Key,D);
        }
        assert(Dubs.at(Key)==D);
        if (V.Now==Phase::Trial)
        {
            assert(Name=="Victoria");
            assert(Key==(V.Gain<V.Need() ? "m52_low":V.Gain>V.Need() ? "m52_high":"m52_ok"));
        }
        if (V.Now==Phase::Entry && Slot==2)
            assert(Key==(V.Sorry ? "m52_sorry":V.Solo ? "m52_name":"m52_left"));
        if (V.Now==Phase::Live && Slot==1)
            assert(Key==(V.Source==Feed::Box ? "m52_box":V.Source==Feed::Van ? "m52_van":
                V.Source==Feed::Coin ? "m52_coin":"m52_hall"));
    }
}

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
    if (!V.Audible())
    {
        assert(Render(V,nullptr,[](Pcm&,const Line&){assert(false);return false;})==Bed);
        return;
    }
    assert(Render(V,nullptr,[](Pcm&,const Line&){return false;})==Bed);
    const auto Bad=Render(V,nullptr,[](Pcm& Track,const Line& L)
    {
        const Tape Empty(4800);
        return Overlay(Track,L,Empty.data(),Empty.size());
    });
    assert(Bad==Bed);
    for (int Parity:{0,1})
    {
        const Tape Bytes=Probe(Parity ? 100:Limit);
        bool Seen[3]{};
        const auto Mixed=Render(V,nullptr,[&](Pcm& Track,const Line& L)
        {
            const int Slot=L.StartMs/Limit;
            assert(Slot>=0 && Slot<3 && !Seen[Slot]);
            Seen[Slot]=true;
            Take At=V;At.T=Slot*2.;
            assert(At.Speaker()==L.Part.Actor && Text(At.Key())==L.Part.Id && Text(At.Line())==L.Part.Text);
            if (Slot%2!=Parity) return false;
            Checked.insert(L.Part.Id);
            return Overlay(Track,L,Bytes.data(),Bytes.size());
        });
        assert(Bed.size()==Mixed.size());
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
            const int L=int(Bed[N])*(4800-1040)/4800-int(Mixed[N]);
            const int R=int(Bed[N+1])*(4800-1040)/4800-int(Mixed[N+1]);
            switch (V.Speaker())
            {
            case Voice::Tsarev:assert(L==16384*60/100 && R==16384*56/100);break;
            case Voice::Utug:assert(L==16384*55/100 && R==16384*60/100);break;
            case Voice::Victoria:assert(L>3500 && R>L && R<6400);break;
            default:assert(false);
            }
        }
    }
}

void Invalid()
{
    Take V;V.Cut(Phase::Entry);
    const Line L{V.Say(),0};
    assert(L.Part.Actor==Voice::Victoria);
    const Pcm Clean(Span,241);
    Pcm Copy=Clean;
    auto Data=Probe(2001);
    assert(!Overlay(Copy,L,nullptr,4800));
    for (size_t Bytes:{size_t(4798),size_t(4801),size_t(Limit*48+2)})
        assert(!Overlay(Copy,L,Data.data(),Bytes));
    for (int At:{-1,1,Limit})
    {
        auto Bad=L;Bad.StartMs=At;
        assert(!Overlay(Copy,Bad,Data.data(),4800));
    }
    std::copy_n("RIFF",4,Data.begin());
    assert(!Overlay(Copy,L,Data.data(),4800) && Copy==Clean);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    Invalid();
    const auto Visit=[](Take V,Phase P)
    {
        V.Cut(P);
        const auto Count=Dubs.size();
        CheckSlots(V);
        if (!V.Audible() || Count!=Dubs.size()) VerifyMix(V);
    };
    for (auto F:{Feed::None,Feed::Box,Feed::Van,Feed::Hall,Feed::Coin})
    {
        Take V;V.Source=F;
        Visit(V,Phase::Idle);
        for (int Prev:{1,2,3})
        {
            V.Solo=Prev==2;V.Sorry=Prev==3;
            Visit(V,Phase::Entry);
        }
        for (int Item:{1,2})
        {
            V.Item=Item;
            Visit(V,Phase::Bench);
            Visit(V,Phase::Inspect);
        }
        Visit(V,Phase::Choose);
        for (int Pick:{1,2})
        {
            V.Pick=Pick;
            Visit(V,Phase::Answer);
            Visit(V,Phase::Review);
        }
        if (F==Feed::None) continue;
        V.Pick=3;
        for (int Gain:{1,2,3})
        {
            V.Gain=Gain;
            Visit(V,Phase::Tune);
            Visit(V,Phase::Trial);
        }
        V.Gain=V.Need();V.Tuned=true;
        Visit(V,Phase::Live);
        Visit(V,Phase::Review);
    }
    assert(Dubs.size()==25 && Windows.size()==25 && Checked.size()==25);
    std::ostringstream Sheet;
    Sheet<<"[\n";
    std::set<std::pair<Text,Text>> Unique;
    std::cout<<"phase,in_ms,out_ms,key,speaker\n";
    for (const auto& [I,Start,Key]:Windows)
    {
        const auto& [Name,Words]=Dubs.at(Key);
        std::cout<<Names[I]<<','<<Start<<','<<Start+Limit<<','<<Key<<','<<Name<<'\n';
        assert(Key.starts_with("m52_") && Unique.emplace(Name,Words).second);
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
    const std::string Name="Docs/Handoff/Advance/lines52.json";
    std::ifstream Saved(Name);
    if (!Saved) Saved.open("unreal/"+Name);
    const std::string Original(std::istreambuf_iterator<char>(Saved),{});
    return Original==Sheet.str() ? 0:1;
}
