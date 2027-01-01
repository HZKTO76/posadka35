// №93. Из unreal/ — ./SummitLines > summit-lines.csv. Тестовый сигнал
// существует только в памяти. Отсутствие дублей не мешает пройти сцену.
#include "../Source/Posadka35/PosadkaSummitLines.h"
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
using namespace PosadkaSummit;
namespace D=PosadkaSummit::Dialogue;
using Text=std::string_view;
using Pcm=std::vector<int16_t>;
constexpr Text Actors[]{"Tsarev","Utug","Dyusha","Roma","Gosha","Vitya"};

void Sheet()
{
    std::set<Text> Keys;
    int Counts[6]{};
    std::ostringstream Script;
    Script<<"[\n";
    for (int I=1;I<Last;++I)
    {
        const auto& L=Lines[I];
        const Text Id=L.Key,Speech=L.Text;
        assert(Id.starts_with("m93_") && Keys.insert(Id).second && L.Actor>=0 && L.Actor<6);
        assert(Actors[L.Actor]==D::Name(L.Actor));
        ++Counts[L.Actor];
        const auto N=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(N && N*1000<=(LimitMs-300)*12);
        if (I>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actors[L.Actor])
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<LimitMs<<"}";
    }
    Script<<"\n]\n";
    assert(Keys.size()==52 && Counts[0]==16 && Counts[1]==21 && Counts[2]==6 &&
        Counts[3]==5 && Counts[4]==3 && Counts[5]==1);
    std::ifstream File("Docs/Handoff/Summit/lines93.json");
    if (!File) File.open("unreal/Docs/Handoff/Summit/lines93.json");
    assert(File && std::string(std::istreambuf_iterator<char>(File),{})==Script.str());
}

std::vector<uint8_t> Tone()
{
    std::vector<uint8_t> Data(48*LimitMs);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto V=uint16_t(I%80<40 ? 10000:-10000);
        Data[I]=uint8_t(V);Data[I+1]=uint8_t(V>>8);
    }
    return Data;
}

// Включая последний сэмпл у границы окна. Никакого влияния на соседей.
void Probe(const Line& L,int At,int Span)
{
    const D::Slot S{L,At};
    const auto Raw=Tone();
    auto Data=Raw;
    const size_t Bytes=Data.size();
    const Pcm Bed(96*Span,4000);
    Pcm Track=Bed;
    for (size_t N:{size_t(4798),Bytes-1,Bytes+2})
        assert(!D::Overlay(Track,S,Data.data(),N));
    assert(!D::Overlay(Track,S,nullptr,Bytes));
    for (int Bad:{-3000,At+1,Span})
        assert(!D::Overlay(Track,{L,Bad},Data.data(),Bytes));
    assert(!D::Overlay(Track,{Lines[Quiet],At},Data.data(),Bytes));
    Data[0]=255;Data[1]=127;
    assert(!D::Overlay(Track,S,Data.data(),Bytes));
    std::fill(Data.begin(),Data.end(),0);
    assert(!D::Overlay(Track,S,Data.data(),Bytes));
    Data=Raw;
    assert(Bed==Track && D::Overlay(Track,S,Data.data(),Bytes) && Data==Raw);
    const int Begin=At*96,End=(At+LimitMs)*96;
    const auto Same=[&](int A,int B){return std::equal(Bed.begin()+A,Bed.begin()+B,Track.begin()+A);};
    assert(Same(0,Begin) && Same(End,Span*96));
    assert(!Same(Begin,Begin+96) && !Same(End-96,End));

    const auto Mic=D::Mic(L,At);
    assert(Mic.StartMs==At && Mic.LimitMs==LimitMs && Mic.Actor==Actors[L.Actor]);
    assert(Mic.Left>0 && Mic.Right>0 && std::max(Mic.Left,Mic.Right)<=70);
    auto Dry=Bed;
    assert(PosadkaConvoy::Dialogue::Mix(Dry,Mic,Raw.data(),Bytes));
    if (L.Actor==2 || L.Actor==3 || L.Actor==5)
    {
        assert(Mic.Left==Mic.Right && Dry!=Track);
        auto Radio=Bed;
        using namespace PosadkaOpenAir::Dialogue;
        assert(Transmit(Radio,Mic,Raw.data(),Bytes,Link::HandsFree) && Radio==Track);
    }
    else
    {
        assert(Dry==Track);
        const int Mid=Begin+96*100;
        // Под голосом остаётся 25% фона.
        assert(Track[Mid]==1000+(L.Actor==0 ? 7000:L.Actor==4 ? 6000:5600));
        assert(Track[Mid+1]==1000+(L.Actor==1 ? 7000:L.Actor==4 ? 6000:5600));
    }
}

std::set<Text> Seen;
void Review(Take V)
{
    const int Span=V.AtShore() ? PosadkaShore::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Legacy ? PosadkaLegacy::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Years ? PosadkaTwoYears::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Apart ? PosadkaApart::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Wave ? PosadkaWave::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Order || V.Now==Phase::Departure ? PosadkaStay::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Tape ? PosadkaTape::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Bog ? PosadkaBog::Foley::SpanMs(V.Cue()):
        V.Now==Phase::Stairs ? PosadkaStairs::Foley::SpanMs(V.Cue()):
        V.LastScene() ? PosadkaCross::Foley::SpanMs(V.Cue()):
        V.Interior() ? PosadkaDisc::Foley::SpanMs(V.Cue()):Foley::SpanMs(V.Cue());
    std::vector<const Line*> Queue;
    const auto Bed=V.AtShore() ? PosadkaShore::Foley::Sound(V.Cue()):
        V.Now==Phase::Legacy ? PosadkaLegacy::Foley::Sound(V.Cue()):
        V.Now==Phase::Years ? PosadkaTwoYears::Foley::Sound(V.Cue()):
        V.Now==Phase::Apart ? PosadkaApart::Foley::Sound(V.Cue()):
        V.Now==Phase::Wave ? PosadkaWave::Foley::Sound(V.Cue()):
        V.Now==Phase::Order || V.Now==Phase::Departure ? PosadkaStay::Foley::Sound(V.Cue()):
        V.Now==Phase::Tape ? PosadkaTape::Foley::Sound(V.Cue()):
        V.Now==Phase::Bog ? PosadkaBog::Foley::Sound(V.Cue()):
        V.Now==Phase::Stairs ? PosadkaStairs::Foley::Sound(V.Cue()):
        V.LastScene() ? PosadkaCross::Foley::Sound(V.Cue()):
        V.Interior() ? PosadkaDisc::Foley::Sound(V.Cue()):Foley::Sound(V.Cue());
    if (V.Now==Phase::Shore || V.Now==Phase::Reply) Queue.resize(1,&Lines[Quiet]);
    if (V.Now==Phase::Wave || V.Now==Phase::Years) Queue.resize(4,&Lines[Quiet]);
    if (V.Now==Phase::Order) Queue.resize(1,&Lines[Quiet]);
    if (V.Now==Phase::Bog || V.Now==Phase::Departure || V.Now==Phase::Tape || V.Now==Phase::Legacy) Queue.resize(2,&Lines[Quiet]);
    if (V.Now==Phase::Stairs || V.Now==Phase::Apart) Queue.resize(3,&Lines[Quiet]);
    if (V.Now==Phase::Chime || (V.Now==Phase::Leave && !V.DealMade)) Queue.push_back(&Lines[Quiet]);
    const auto Missing=D::Render(V,[&](Pcm&,const Line& L,int At)
    {
        const int I=int(Queue.size());
        assert(At==I*3000 && At+LimitMs<=Span && &L==&Lines[V.Phrase(I)]);
        Queue.push_back(&L);
        return false;
    });
    assert(Bed.size()==size_t(Span)*96 && Missing==Bed);
    if (V.Loop() || !Span)
    {
        assert(Queue.empty() && V.Speak().Actor<0);
        return;
    }
    assert(int(Queue.size())*3000==Span && V.Duration()*1000==Span);
    const auto PhaseId=V.Now;
    for (int Hz:{30,60,120}) for (bool Audio:{false,true})
    {
        Take Run=V;
        PosadkaPlayout::Tail Tail;
        if (Audio) Tail.Arm(Span*.001);
        int N=0;
        do
        {
            const int I=N/(3*Hz);
            const bool Speaking=N*1000<Span*Hz && (N%(3*Hz))*1000<LimitMs*Hz;
            assert(&Run.Speak()==(Speaking ? Queue[I]:&Lines[Quiet]));
            Run.Advance(Audio ? Tail.Step(Run.T,1.f/Hz):1./Hz,0,false,false);
            ++N;assert(N<=(Span/1000+1)*Hz);
        } while (Run.Now==PhaseId);
        const int Guard=Audio ? int(std::lround(PosadkaPlayout::Margin*1000)):0;
        assert(!Tail.End && N==((Span+Guard)*Hz+999)/1000);
        if (PhaseId==Phase::Stairs && V.Pick==3) assert(Run.Now==Phase::Tape && !Run.AtStairs());
        if (PhaseId==Phase::Tape) assert(Run.Now==Phase::LastFrame && Run.AtTape() && !Run.Cue());
    }
    int At=0;
    for (const auto* L:Queue)
    {
        if (L->Actor>=0 && Seen.insert(L->Key).second)
        {
            Probe(*L,At,Span);
            for (int Hz:{30,60,120})
                std::cout<<Hz<<','<<L->Key<<','<<Actors[L->Actor]<<','<<At<<','<<At+LimitMs
                         <<','<<Span<<','<<(L->Actor==2 || L->Actor==3 || L->Actor==5 ? "radio":"direct")<<'\n';
        }
        At+=3000;
    }
    // Пропущенная середина не сдвигает следующую реплику.
    if (V.Now==Phase::Approach)
    {
        const auto Data=Tone();
        const auto Partial=D::Render(V,[&](Pcm& Out,const Line& L,int Start)
        {
            return Start!=3000 && D::Overlay(Out,{L,Start},Data.data(),Data.size());
        });
        for (int I=0;I<3;++I)
        {
            constexpr int Width=3000*96;
            assert(std::equal(Bed.begin()+I*Width,Bed.begin()+(I+1)*Width,Partial.begin()+I*Width)==(I==1));
        }
    }
}
}
int main()
{
    Sheet();
    std::cout<<"hz,key,speaker,start_ms,end_ms,phase_ms,channel\n";
    Take V;
    for (auto P:{Phase::Off,Phase::Hold,Phase::Land,Phase::Abort,Phase::Relay,Phase::Listen,Phase::End})
    {
        V.Cut(P);Review(V);
    }
    for (bool Known:{false,true})
    {
        V.Known=Known;
        V.CodeUsed=Known;V.Cut(Phase::Unlock);Review(V);
        for (bool DealMade:{false,true})
        {
            V.DealMade=DealMade;V.Cut(Phase::Approach);Review(V);
        }
        for (bool Protocol:{false,true}) for (bool Answered:{false,true})
        {
            V.Protocol=Protocol;V.Answered=Answered;V.Cut(Phase::Cross);Review(V);
        }
    }
    for (auto P:{Phase::Choice,Phase::Chime,Phase::Done}) {V.Cut(P);Review(V);}
    for (bool DealMade:{false,true})
    {
        V.DealMade=DealMade;V.Cut(Phase::Leave);Review(V);
        for (int Id=0;Id<4;++Id)
        {
            V.Phone=Id>=2;V.Protocol=Id==3;V.Distract=Id>0;
            V.Cut(Phase::Office);Review(V);V.Cut(Phase::Grab);Review(V);
        }
    }
    for (bool DealMade:{false,true}) for (bool Split:{false,true})
    {
        V.DealMade=DealMade;V.Split=Split;
        V.Bond=Split ? PosadkaChapters::Trust::Split:PosadkaChapters::Trust::Partners;
        for (auto P:{Phase::Arrival,Phase::Select,Phase::Confirm,Phase::LastFrame}) {V.Cut(P);Review(V);}
        for (int I=1;I<=int(V.Options().size());++I) {V.Pick=I;V.Cut(Phase::Answer);Review(V);
            if (V.AtTower())
            {
                V.Cut(Phase::Stairs);Review(V);
                if (V.Pick==3) for (int Id=49;Id<=51;++Id)
                {
                    auto E=V;
                    E.CopyTape=Id>49;E.DuoCredit=Id==51;
                    E.Cut(Phase::Tape);assert(E.Cue()==Id);Review(E);
                    E.Cut(Phase::LastFrame);assert(!E.Cue());Review(E);
                }
                if (V.Pick==2)
                {
                    auto E=V;
                    E.Cut(Phase::Order);Review(E);
                    for (int Id=46;Id<=48;++Id)
                    {
                        E.ShareRun=Id>46;E.Known=Id==48;
                        E.Cut(Phase::Departure);assert(E.Cue()==Id);Review(E);
                    }
                }
                if (V.Pick==1) for (int Id=41;Id<=44;++Id)
                {
                    auto E=V;
                    E.Feed=Id>=42;E.Known=Id>=43;E.Protocol=Id==44;
                    E.Cut(Phase::Bog);assert(E.Cue()==Id);Review(E);
                }
            }
            if (V.Split) {V.Cut(Phase::Apart);Review(V);}}
        if (V.AtBridge()) for (int I=4;I<=7;++I)
        {
            V.Pick=I==4 ? 1:2;
            V.WaveEnding=I;V.Cut(Phase::Wave);Review(V);
            if (I==4 || I==5)
            {
                auto E=V;E.MoneyForCar=true;
                E.Cut(Phase::Legacy);assert(E.Cue()==52);Review(E);
                E.Cut(Phase::LastFrame);assert(!E.Cue());Review(E);
            }
            if (V.Reunited()) {V.Cut(Phase::Years);Review(V);}
            if (V.Reached())
            {
                V.Cut(Phase::Shore);Review(V);
                V.Cut(Phase::Reply);Review(V);
                V.Knocked=true;Review(V);
            }
        }
    }
    assert(Seen.size()==Last-1);
}
