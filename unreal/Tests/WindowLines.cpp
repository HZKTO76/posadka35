// №50. ./WindowLines [lines50.json] > contract-lines.csv
// Без аргумента сверяет заказ с Docs/Handoff/Window/lines50.json.
#include "../Source/Posadka35/PosadkaWindowLines.h"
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
using namespace PosadkaWindow;
using namespace PosadkaWindow::Dialogue;
using Pcm=std::vector<int16_t>;
using Text=std::string_view;
using Tape=std::vector<uint8_t>;
constexpr Text Names[]={"Idle","Entry","Ticket","Scan","Wrong","Proof","Choose","Answer","Review"};
constexpr int Seconds[]={0,8,4,0,4,8,0,8,4};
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
        const Text Name=Actor(C.Role);
        const auto D=std::make_pair(Name,Text(V.Line()));
        assert(!D.second.empty() && D.second.find_first_of("\r\n\t")==Text::npos);
        if (F%(Hz*2)==0)
        {
            Windows.emplace(int(V.Now),Slot*Limit,C.Key);
            Dubs.emplace(C.Key,D);
        }
        assert(Dubs.at(C.Key)==D);
        if (V.Now==Phase::Ticket && !Slot)
        {
            assert(Name=="Vika" && Text(C.Key)=="m50_ticket"+std::to_string(V.TicketNo()));
            assert(V.TicketNo()==(V.Deal==1 ? 14:V.Deal==2 ? 35:71));
        }
        if (V.Now==Phase::Review && !Slot) assert(Name=="Vika");
        if (Text(C.Key)=="m50_radio") assert(Name=="Vika" && D.second.starts_with("Виктория."));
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

std::set<Text> Checked;
void VerifyMix(Take V)
{
    const auto Bed=Foley::Sound(V);
    if (!V.Audible())
    {
        assert(Render(V,[](Pcm&,const Line&){assert(false);return false;})==Bed);
        return;
    }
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
        bool Seen[4]{};
        const auto Mixed=Render(V,[&](Pcm& Track,const Line& L)
        {
            const int Slot=L.StartMs/Limit;
            assert(Slot>=0 && Slot<4 && !Seen[Slot]);
            Seen[Slot]=true;
            assert(Text(L.Text)==Dubs.at(L.Part.Key).second);
            if (Slot%2!=Parity) return false;
            Checked.insert(L.Part.Key);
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
            if (V.Speaker()==Voice::Vika)
            {
                const int Right=int(Bed[N+1])*(4800-1040)/4800-int(Mixed[N+1]);
                assert(Peak>3500 && Peak<5500 && Right>Peak && Right<6400);
            }
            else assert(Peak==16384*Direct/100);
        }
    }
}

void InvalidPhone()
{
    Take V;V.Cut(Phase::Entry);
    const Line L{Select(V,0),0,V.Line()};
    assert(L.Part.Role==Voice::Vika);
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
    InvalidPhone();
    for (int Deal:{1,2,3}) for (bool Stamp:{false,true}) for (int Pick:{1,2,3})
    for (bool Help:{false,true}) for (int Row=0;Row<4;++Row)
    {
        Take V;V.Deal=Deal;V.Stamped=Stamp;V.Assisted=Help;V.Pick=Pick;V.Row=Row;
        for (int I=0;I<int(std::size(Names));++I)
        {
            V.Cut(Phase(I));
            if (V.Now==Phase::Wrong && Row==V.Target()) continue;
            if (V.Now==Phase::Proof && Row!=V.Target()) continue;
            CheckSlots(V);
            // Оба порядка загрузки соседних дублей для каждого уникального ключа.
            if (Pick==Deal && Help==Stamp &&
                (Row==V.Target() || (V.Now==Phase::Wrong && (Row==2 || Row==(V.Target()+1)%4))))
                VerifyMix(V);
        }
    }
    assert(Dubs.size()==33 && Windows.size()==33 && Checked.size()==33);
    std::ostringstream Sheet;
    Sheet<<"[\n";
    std::set<std::pair<Text,Text>> Unique;
    std::cout<<"phase,in_ms,out_ms,key,speaker\n";
    for (const auto& [I,Start,Key]:Windows)
    {
        const auto& [Name,Words]=Dubs.at(Key);
        std::cout<<Names[I]<<','<<Start<<','<<Start+Limit<<','<<Key<<','<<Name<<'\n';
        assert(Key.starts_with("m50_") && Unique.emplace(Name,Words).second);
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
    const std::string Name="Docs/Handoff/Window/lines50.json";
    std::ifstream Saved(Name);
    if (!Saved) Saved.open("unreal/"+Name);
    const std::string Original(std::istreambuf_iterator<char>(Saved),{});
    return Original==Sheet.str() ? 0:1;
}
