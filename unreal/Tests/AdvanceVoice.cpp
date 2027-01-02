// Из unreal/ — c++ -std=c++20 -O2 -ISource/Posadka35 Tests/AdvanceVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o AdvanceVoice
// ./AdvanceVoice [Content/PosadkaStory/Voices] — без пути синтетический сигнал длины дубля.
// Аргумент "-" принимает подряд исходные PCM №52–54 по порядку PosadkaMountedVoices.inl.
#include "PosadkaAdvanceLines.h"
#include "PosadkaBankYard.h"
#include "PosadkaBankYardLines.h"
#include "PosadkaBusStopLines.h"
#include "PosadkaMountedVoices.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>
#include <string_view>
#include <type_traits>

namespace
{
namespace A=PosadkaAdvance;
namespace B=PosadkaBankYard;
namespace S=PosadkaBusStop;
namespace Air=PosadkaOpenAir::Dialogue;
namespace Speech=PosadkaConvoy::Dialogue;
using Text=std::string_view;
using Bytes=std::vector<uint8_t>;
using Stereo=std::vector<int16_t>;
using Clip=PosadkaMountedVoices::Take;
std::map<Text,Bytes> Clips;
std::set<Text> Heard;
int Phases=0,Lines=0;

void Load(const std::filesystem::path& Root)
{
    const auto Read=[&](Clip L)
    {
        const Text Path=L.Path;
        const auto Key=Path.substr(3,Path.size()-7);
        auto& Data=Clips[Key];
        Data.resize(L.Bytes);
        if (Root.empty())
        {
            uint32_t State=L.Adler;
            for (size_t I=0;I<Data.size();I+=2)
            {
                State=1664525u*State+1013904223u;
                const auto Sample=uint16_t(int(State>>18)-8192);
                Data[I]=uint8_t(Sample);Data[I+1]=uint8_t(Sample>>8);
            }
            return;
        }
        if (Root=="-") std::cin.read(reinterpret_cast<char*>(Data.data()),L.Bytes);
        else
        {
            std::ifstream File(Root/Path,std::ios::binary);
            Data.assign(std::istreambuf_iterator<char>(File),{});
        }
        assert(L.Matches(Data.data(),int32_t(Data.size())));
    };
    for (const auto& L:PosadkaMountedVoices::Required)
    {
        const Text Path=L.Path;
        if (Path.starts_with("52/") || Path.starts_with("53/") || Path.starts_with("54/")) Read(L);
    }
    assert(Clips.size()==25+13+28);
    if (Root=="-") assert(std::cin.good() && std::cin.peek()==EOF);
}

// Независимая разметка ролей. В салоне №53 герои меняются местами.
enum class Pathway {Live,Phone,HandsFree};
struct Route {Text Actor,Who;int Left,Right;Pathway Via=Pathway::Live;};
constexpr Route T{"Tsarev","ЦАРЁВ",60,56},U{"Utug","УТЮГ",55,60},
    Victoria{"Victoria","ВИКТОРИЯ",50,62,Pathway::Phone},
    Passenger{"Tsarev","ЦАРЁВ",51,64},Driver{"Utug","УТЮГ",64,51},
    PhoneCall{"Kasper","КАСПЕР",48,57,Pathway::Phone},
    Vika{"Vika","ВИКА",57,60,Pathway::HandsFree},
    Kasper{"Kasper","КАСПЕР",57,60,Pathway::HandsFree},
    Anton{"Anton","АНТОН",57,60,Pathway::HandsFree};
struct Slot {Text Key;Route Speaker;};

void Reference(Stereo& Out,const Slot& At,int Ms,int Limit,const Bytes& Data)
{
    const auto& R=At.Speaker;
    const Speech::Line Mic{{},At.Key.data(),R.Actor.data(),"",Ms,Limit,R.Left,R.Right};
    if (R.Via==Pathway::Live) assert(Speech::Mix(Out,Mic,Data.data(),Data.size()));
    else assert(Air::Transmit(Out,Mic,Data.data(),Data.size(),
        R.Via==Pathway::Phone ? Air::Link::Phone:Air::Link::HandsFree));
}

Text ActorName(A::Voice Role){return A::Dialogue::Actor(Role);}
Text ActorName(S::Voice Role){return S::Dialogue::Actor(Role);}

template<class Renderer>
std::vector<Text> Check(Renderer Render,const Stereo& Dry,int Limit,std::initializer_list<Slot> Script)
{
    const size_t Width=96*Limit;
    assert(Dry.size()==Width*Script.size());
    // Без PCM слышны только шумы. Пустой или неверный дубль не глушит фон.
    const auto Missing=Render([](Stereo& Out,const auto& L)
    {
        assert(!Overlay(Out,L,nullptr,0));
        const Bytes Silence(4800);
        assert(!Overlay(Out,L,Silence.data(),Silence.size()));
        return false;
    });
    assert(Missing==Dry);
    auto Expected=Dry;
    Stereo Voice(Dry.size());
    std::vector<Text> Captions(Script.size());
    const auto Mixed=Render([&](Stereo& Out,const auto& L)
    {
        assert(L.StartMs>=0 && L.StartMs%Limit==0);
        const auto Index=size_t(L.StartMs/Limit);
        assert(Index<Script.size() && Captions[Index].empty());
        const auto& At=Script.begin()[Index];
        assert(!At.Key.empty());
        if constexpr (std::is_same_v<std::decay_t<decltype(L)>,B::Dialogue::Slot>)
        {
            assert(At.Key==L.Part.Key && At.Speaker.Actor==B::Dialogue::Actor(L.Part.Role));
        }
        else assert(At.Key==L.Part.Id && At.Speaker.Actor==ActorName(L.Part.Actor));
        Captions[Index]=L.Part.Text;
        assert(!Captions[Index].empty());
        const auto& Data=Clips.at(At.Key);
        assert(Air::Valid(Data.data(),Data.size(),Limit));
        assert(!Overlay(Out,L,Data.data(),Data.size()-1));
        assert(Overlay(Out,L,Data.data(),Data.size()));
        Reference(Expected,At,L.StartMs,Limit,Data);
        Reference(Voice,At,L.StartMs,Limit,Data);
        Heard.insert(At.Key);
        ++Lines;
        return true;
    });
    assert(Mixed==Expected);
    // Один пропавший файл не должен сдвигать следующие голоса или их титры.
    const auto First=std::find_if(Script.begin(),Script.end(),[](Slot At){return !At.Key.empty();});
    assert(First!=Script.end());
    const auto Gap=size_t(First-Script.begin());
    const auto Partial=Render([&](Stereo& Out,const auto& L)
    {
        const auto I=size_t(L.StartMs/Limit);
        assert(Captions.at(I)==L.Part.Text);
        if (I==Gap) return Overlay(Out,L,nullptr,0);
        const auto& Data=Clips.at(Script.begin()[I].Key);
        return Overlay(Out,L,Data.data(),Data.size());
    });
    std::copy_n(Dry.begin()+Gap*Width,Width,Expected.begin()+Gap*Width);
    assert(Partial==Expected);
    for (size_t I=0;I<Script.size();++I)
    {
        const auto& At=Script.begin()[I];
        const auto Start=Width*I;
        const auto End=Start+(At.Key.empty() ? 0:2*Clips.at(At.Key).size());
        assert(At.Key.empty()==Captions[I].empty() && End<=Start+Width);
        int Quiet=0;
        for (size_t J=Start;J<End;++J)
        {
            assert(Mixed[J]>-32768 && Mixed[J]<32767);
            const int Background=int(Mixed[J])-Voice[J];
            assert(Background>=std::min(Dry[J]/4,int(Dry[J])) &&
                   Background<=std::max(Dry[J]/4,int(Dry[J])));
            if (std::abs(Dry[J])>=8 && std::abs(Voice[J])>=50 && Background==Dry[J]/4) ++Quiet;
        }
        if (!At.Key.empty()) assert(Quiet>480);
        assert(std::equal(Dry.begin()+End,Dry.begin()+Start+Width,Mixed.begin()+End));
    }
    ++Phases;
    return Captions;
}

template<class Take,class Phase>
void Scene(Take V,Phase Now,std::initializer_list<Slot> Script)
{
    V.Cut(Now);
    const auto Render=[&](auto LoadClip)
    {
        if constexpr (std::is_same_v<Take,A::Take>) return A::Dialogue::Render(V,nullptr,LoadClip);
        else return S::Dialogue::Render(V,LoadClip);
    };
    const auto Dry=[&]{
        if constexpr (std::is_same_v<Take,A::Take>) return A::Foley::Sound(V);
        else return S::Foley::Sound(V);
    }();
    const auto Captions=Check(Render,Dry,2000,Script);
    for (const int Hz:{30,60,120})
    {
        auto Run=V;
        for (int Frame=0;Frame<int(Script.size())*2*Hz;++Frame)
        {
            const auto I=Frame/(2*Hz);
            const auto& At=Script.begin()[I];
            assert(Run.Now==Now && At.Speaker.Who==Run.Who() && At.Key==Run.Key());
            if (!At.Key.empty()) assert(Captions[I]==Run.Line());
            Run.Advance(1./Hz,0,false);
        }
        assert(Run.Now!=Now || (Run.Ready() && !*Run.Who()));
    }
}

void Advance()
{
    using enum A::Phase;
    A::Take V;
    for (int I=1;I<=3;++I)
    {
        V.Sorry=I==1;V.Solo=I==2;
        Scene(V,Entry,{{"m52_cash",Victoria},{"m52_after",T},
            {V.Sorry ? "m52_sorry":V.Solo ? "m52_name":"m52_left",U}});
        V.Pick=I;
        Scene(V,Review,{{"m52_disk",Victoria},{"m52_keys",T}});
    }
    V.Pick=0;V.Item=1;
    Scene(V,Inspect,{{"m52_sub",T},{"m52_show",U}});
    V.Item=2;
    Scene(V,Inspect,{{"m52_kit",U},{"m52_shift",T}});
    V.Pick=1;
    Scene(V,Answer,{{"m52_sell",T},{"m52_empty",U},{"m52_rap",T}});
    V.Pick=2;
    Scene(V,Answer,{{"m52_pawn",T},{"m52_ring",U},{"m52_call",T}});
    V.Pick=3;
    using enum A::Feed;
    V.Source=Box;
    for (int I=1;I<=3;++I)
    {
        V.Gain=I;
        Scene(V,Trial,{{},{I==1 ? "m52_low":I==2 ? "m52_ok":"m52_high",Victoria}});
    }
    for (auto F:{Box,Van,Hall,Coin})
    {
        V.Source=F;V.Gain=V.Need();V.Tuned=true;
        Scene(V,Live,{{},{F==Box ? "m52_box":F==Van ? "m52_van":F==Hall ? "m52_hall":"m52_coin",
            F==Box || F==Van ? U:T},{"m52_paid",Victoria}});
    }
}

void BankYard()
{
    using enum B::Event;
    const auto Event=[](B::Event E,Slot At)
    {
        const auto Render=[&](auto Read){return B::Dialogue::Render(E,Read);};
        const auto Captions=Check(Render,B::Foley::Sound(E),2400,{At});
        for (const int Hz:{30,60,120})
        {
            B::Run Run;
            Run.Say(E);
            for (int I=0;I<Hz*24/10;++I)
            {
                assert(Run.Playing==E && At.Speaker.Who==B::Who(Run.Playing));
                assert(Captions[0]==B::Line(Run.Playing));
                Run.Tick(1./Hz);
            }
            assert(!Run.Speaking());
        }
    };
    Event(Start,{"m53_bank",Passenger});
    Event(MissingSub,{"m53_silence",Driver});
    Event(MissingKit,{"m53_father",Passenger});
    Event(Live,{"m53_rattle",Driver});
    Event(Fork,{"m53_yard",Passenger});
    Event(Raise,{"m53_raise",Driver});
    Event(Bypass,{"m53_round",Driver});
    Event(TooLow,{"m53_low",Passenger});
    Event(Slow,{"m53_slow",Passenger});
    Event(Pass,{"m53_rear",Passenger});
    Event(Call,{"m53_school",PhoneCall});
    Event(NoCall,{"m53_quiet",Driver});
    Event(Arrive,{"m53_stop",Passenger});
}

void BusStop()
{
    using enum S::Phase;
    S::Take V;
    Scene(V,Entry,{{"m54_bus",U},{"m54_meter",Vika},{"m54_kids",T}});
    Scene(V,Check,{{"m54_fine",Vika},{"m54_share",U}});
    V.Pick=1;
    Scene(V,Answer,{{"m54_pay",T},{"m54_ours",U},{"m54_mono",T}});
    Scene(V,Depart,{{},{"m54_debit",Vika},{"m54_sample",U},{"m54_hook",T}});
    V.Pick=2;
    Scene(V,Miss,{{"m54_blur",U}});
    for (bool Detour:{false,true})
    {
        V.Detour=Detour;
        Scene(V,Answer,{{"m54_shift",T},{Detour ? "m54_late":"m54_early",Anton},{"m54_stamp",U}});
        Scene(V,Depart,{{},{Detour ? "m54_whole":"m54_debit",Vika},{"m54_sample",U},{"m54_hook",T}});
    }
    V.Pick=3;V.Seal=true;
    Scene(V,Check,{{"m54_seal",U},{"m54_clause",T}});
    Scene(V,Answer,{{"m54_paper",T},{"m54_seen",Vika},{"m54_attach",U}});
    V.Call=true;V.Seal=false;
    Scene(V,Entry,{{"m54_right",U},{"m54_meter",Vika},{"m54_kids",T}});
    Scene(V,Check,{{"m54_time",Kasper},{"m54_screen",U}});
    Scene(V,Answer,{{"m54_ask",T},{"m54_sent",Kasper},{"m54_check",Vika}});
    Scene(V,Depart,{{},{"m54_whole",Vika},{"m54_sample",U},{"m54_hook",T}});
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    Load(argc>1 ? argv[1]:"");
    Advance();
    BankYard();
    BusStop();
    assert(Heard.size()==Clips.size());
    // Необязательный второй путь — только для сравнения постановки с №52,
    // вариант 2, секунды 16…22. Не перезаписываем источники озвучки.
    if (argc==3)
    {
        const std::filesystem::path Out=argv[2];
        if (Out.extension()!=".s16" || std::filesystem::exists(Out)) return 2;
        A::Take V;
        V.Pick=2;V.Cut(A::Phase::Answer);
        const auto Mix=A::Dialogue::Render(V,nullptr,[](Stereo& Bed,const A::Dialogue::Line& L)
        {
            const auto& PCM=Clips.at(L.Part.Id);
            assert(A::Dialogue::Overlay(Bed,L,PCM.data(),PCM.size()));
        });
        assert(Mix.size()==6*96000);
        std::ofstream File(Out,std::ios::binary);
        File.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(Mix.size()*sizeof(int16_t)));
        File.close();
        if (!File) return 3;
    }
    std::printf("AdvanceVoice %s: %zu clips, %d cues, %d phases, 30/60/120 Hz\n",
        argc>1 ? "PCM":"synthetic",Heard.size(),Lines,Phases);
}
