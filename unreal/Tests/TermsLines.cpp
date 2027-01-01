// №92. Из unreal/ — ./TermsLines > terms-lines.csv. Тестовый сигнал
// живёт только в памяти. Реальные дубли из ElevenLabs не требуются.
#include "../Source/Posadka35/PosadkaTermsLines.h"
#include "../Source/Posadka35/PosadkaPlayout.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <string_view>

namespace
{
using namespace PosadkaTerms;
using Text=std::string_view;
namespace D=PosadkaTerms::Dialogue;

// Крайний допустимый размер, паузы вне дубля и раздельная панорама трёх голосов.
void Probe(const Line& L,int At,int Span)
{
    const size_t Bytes=48*L.Limit;
    std::vector<uint8_t> Data(Bytes);
    for (size_t I=0;I<Bytes;I+=2) {Data[I]=0x10;Data[I+1]=0x27;} // +10000
    const auto Raw=Data;
    const std::vector<int16_t> Bed(96*Span,4000);
    auto Track=Bed;
    for (size_t N:{size_t(4798),Bytes-1,Bytes+2})
        assert(!D::Overlay(Track,L,At,Data.data(),N));
    assert(!D::Overlay(Track,L,At,nullptr,Bytes));
    assert(!D::Overlay(Track,L,Span-L.Limit+1,Data.data(),Bytes));
    assert(!D::Overlay(Track,Lines[Quiet],At,Data.data(),Bytes));
    assert(Track==Bed && D::Overlay(Track,L,At,Data.data(),Bytes) && Data==Raw);
    const int Begin=96*At,End=96*(At+L.Limit);
    assert(std::equal(Bed.begin(),Bed.begin()+Begin,Track.begin()));
    assert(std::equal(Bed.begin()+End,Bed.end(),Track.begin()+End));
    // На плато от фона осталось 25% в обоих каналах.
    for (int I=Begin+96*100;I<End-96*100;I+=2)
    {
        assert(Track[I]==1000+(L.Actor==1 ? 6900:5700));
        assert(Track[I+1]==1000+(L.Actor==2 ? 7000:6100));
    }
}

void Sheet()
{
    std::ostringstream Script;
    Script<<"[\n";
    std::set<Text> Names;
    int Counts[3]{};
    for (int I=1;I<CountWords;++I)
    {
        const Line& L=Lines[I];
        const Text Id=L.Key,Speech=L.Text;
        assert(Id.starts_with("m92_") && Names.insert(Id).second && L.Actor>=0 && L.Actor<3);
        ++Counts[L.Actor];
        assert(!Speech.empty() && Speech.find_first_of("\r\n\t")==Text::npos);
        const auto N=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(N*1000<=(L.Limit-300)*12);
        if (I>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(D::Name(L.Actor))
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<L.Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Names.size()==27 && Counts[0]==10 && Counts[1]==10 && Counts[2]==7);
    std::ifstream File("Docs/Handoff/Terms/lines92.json");
    if (!File) File.open("unreal/Docs/Handoff/Terms/lines92.json");
    assert(File && std::string(std::istreambuf_iterator<char>(File),{})==Script.str());
}

struct Slot {const Line* L;int From,To;};
void Review(int Hz)
{
    std::set<Text> Seen;
    // Три исхода QTE, три ответа друзей, все сочетания улик и обе развязки.
    // С отключённым звуком, с одними шумами и с полной очередью дублей.
    for (int Audio=0;Audio<3;++Audio)
    for (int Door=0;Door<3;++Door) for (int Reply=0;Reply<3;++Reply)
    for (int Clues=0;Clues<8;++Clues) for (bool Ask:{false,true}) for (int Pick:{1,2})
    {
        Take V;
        V.Cut(Scene::Walk);
        V.FirstUtug=Door==2;V.Start.Game.Caught=Door==1;
        V.Answered=Reply==2;V.Start.Game.Starlet=Reply==1;
        V.Protocol=Clues&1;V.Roma=Clues&2;V.Ticket=Clues&4;
        int Visited=0;
        while (V.Now!=Scene::End)
        {
            const int Ms=D::Length(V),BeatId=V.BeatIndex;
            const auto Phase=V.Now;
            std::vector<Slot> Slots;
            D::Place(V,[&](const Line& L,int At)
            {
                assert(At>=0 && At+L.Limit<=Ms && (Slots.empty() || At>=Slots.back().To+100));
                Slots.push_back({&L,At,At+L.Limit});
                if (Seen.insert(L.Key).second)
                {
                    Probe(L,At,Ms);
                    std::cout<<Hz<<','<<L.Key<<','<<D::Name(L.Actor)<<','<<At<<','<<At+L.Limit<<','<<Ms<<'\n';
                }
            });
            assert(Slots.size()==(Phase==Scene::Result ? 2u:Ms ? 1u:0u));
            const bool Playing=Ms && (Audio==2 || (Audio==1 && (Phase==Scene::Walk || Phase==Scene::Result)));
            PosadkaPlayout::Tail Tail;
            if (Playing) Tail.Arm(Ms*.001);
            int N=0;
            do
            {
                const Line* Active=nullptr;
                for (const auto& S:Slots)
                    if (N*1000>=S.From*Hz && N*1000<S.To*Hz) Active=S.L;
                assert(V.Speaker()==(Active ? Active->Actor:-1));
                assert(!Active || &V.Cue()==Active);
                const float Level=V.Voice();
                assert(Level>=0.f && Level<=1.f && (Active || Level==0.f));
                const double Step=Audio ? Tail.Step(V.T,1.f/Hz):1./Hz;
                V.Advance(Step,Ask && !V.Asked ? 3:Pick,true);
                ++N;
                assert(N<=8*Hz);
            } while (V.Now==Phase && V.BeatIndex==BeatId);
            assert(!Tail.End);
            const int Guard=Playing ? int(std::lround(PosadkaPlayout::Margin*1000)):0;
            if (Ms) assert(N==((Ms+Guard)*Hz+999)/1000);
            Visited+=int(Slots.size());
        }
        assert(V.Pick==Pick && V.Asked==Ask && Visited==9+int(V.Answered)+2*int(Ask));
    }
    assert(Seen.size()==CountWords-1);
}
}
int main()
{
    Sheet();
    std::cout<<"hz,key,speaker,start_ms,end_ms,phase_ms\n";
    for (int Hz:{30,60,120}) Review(Hz);
}
