// Из unreal/ — c++ -std=c++20 -O2 -ISource/Posadka35 Tests/BankVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o BankVoice
// ./BankVoice [Content/PosadkaStory/Voices] — без пути синтетический сигнал длины дубля.
// Аргумент "-" принимает подряд исходные PCM №55–59 по порядку PosadkaMountedVoices.inl.
// Второй путь .s16 экспортирует Help №55 (вариант 1, 16,2–24,2 с), LR PCM16 48 кГц.
#include "PosadkaCourtesyLines.h"
#include "PosadkaBraceLines.h"
#include "PosadkaEightLines.h"
#include "PosadkaEscape.h"
#include "PosadkaEscapeLines.h"
#include "PosadkaFundLines.h"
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
namespace C=PosadkaCourtesy;
namespace B=PosadkaBrace;
namespace E=PosadkaEight;
namespace X=PosadkaEscape;
namespace F=PosadkaFund;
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
        if (Path>="55/" && Path<"60/") Read(L);
    }
    assert(Clips.size()==16+18+22+14+28);
    if (Root=="-") assert(std::cin.good() && std::cin.peek()==EOF);
}

// Независимая разметка маршрутов. В галерее слышно отражение от лестницы.
// В №58 позиция зависит от водителя, в №59 Рома выходит на громкую связь.
enum class Pathway {Live,Hall,HandsFree};
struct Route {Text Actor,Who;int Left,Right;Pathway Via=Pathway::Live;};
constexpr Route T{"Tsarev","ЦАРЁВ",62,55},U{"Utug","УТЮГ",55,62},
    Guard{"Guard","СТОРОЖ",51,59},Anton{"Anton","АНТОН",60,49},
    Elder{"Elder","СТАРИК",57,57},Cashier{"Cashier","КАССИР",57,57},Buddy{"Bpanchik","БПАНЧИК",51,62},
    Distant{"Anton","АНТОН",53,46,Pathway::Hall},Roma{"Roma","РОМА",58,42},
    TableT{"Tsarev","ЦАРЁВ",54,62},TableU{"Utug","УТЮГ",62,54},
    Call{"Roma","РОМА",55,59,Pathway::HandsFree};
struct Slot {Text Key;Route Speaker;};

void Reference(Stereo& Out,const Slot& At,int Ms,int Limit,const Bytes& Data)
{
    const auto& R=At.Speaker;
    const Speech::Line Mic{{},At.Key.data(),R.Actor.data(),"",Ms,Limit,R.Left,R.Right};
    if (R.Via==Pathway::HandsFree)
        assert(Air::Transmit(Out,Mic,Data.data(),Data.size(),Air::Link::HandsFree));
    else if (R.Via==Pathway::Hall)
    {
        constexpr size_t Delay=24*31; // 31 мс исходной моно записи
        const auto Read=[&](size_t I){return int(int16_t(Data[2*I]+256*Data[2*I+1]));};
        Bytes Echo(Data.size());
        for (size_t I=0;I<Data.size()/2;++I)
        {
            const uint16_t Value=uint16_t((4*Read(I)+(I<Delay ? 0:Read(I-Delay)))/5);
            Echo[2*I]=uint8_t(Value);Echo[2*I+1]=uint8_t(Value>>8);
        }
        assert(Speech::Mix(Out,Mic,Echo.data(),Echo.size()));
    }
    else assert(Speech::Mix(Out,Mic,Data.data(),Data.size()));
}

Text ActorName(C::Voice Role){return C::Dialogue::Actor(Role);}
Text ActorName(B::Voice Role){return B::Dialogue::Actor(Role);}
Text ActorName(E::Voice Role){return E::Dialogue::Actor(Role);}
Text ActorName(F::Voice Role){return F::Dialogue::Actor(Role);}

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
        if constexpr (std::is_same_v<std::decay_t<decltype(L)>,X::Dialogue::Slot>)
        {
            assert(At.Key==L.Part.Key && At.Speaker.Actor==X::Dialogue::Actor(L.Part.Role));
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
    if (First==Script.end()) {assert(Dry==Mixed);++Phases;return Captions;}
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
    constexpr int Limit=std::is_same_v<Take,F::Take> ? 2400:2000;
    const auto Render=[&](auto Read)
    {
        if constexpr (std::is_same_v<Take,C::Take>) return C::Dialogue::Render(V,Read);
        if constexpr (std::is_same_v<Take,B::Take>) return B::Dialogue::Render(V,Read);
        if constexpr (std::is_same_v<Take,E::Take>) return E::Dialogue::Render(V,Read);
        if constexpr (std::is_same_v<Take,F::Take>) return F::Dialogue::Render(V,Read);
    };
    const auto Dry=Render([](Stereo&,const auto&){return false;});
    const auto Captions=Check(Render,Dry,Limit,Script);
    for (const int Hz:{30,60,120})
    {
        auto Run=V;
        const int Frames=Limit*Hz/1000;
        for (int Frame=0;Frame<int(Script.size())*Frames;++Frame)
        {
            const auto I=Frame/Frames;
            const auto& At=Script.begin()[I];
            const auto Cue=Run.Say();
            assert(Run.Now==Now && Run.Part()==I && At.Key==Cue.Id && At.Speaker.Actor==ActorName(Cue.Actor));
            if constexpr (!std::is_same_v<Take,F::Take>) assert(At.Speaker.Who==Run.Who());
            if (!At.Key.empty()) assert(Captions[I]==Cue.Text);
            Run.Advance(1./Hz,0,false);
        }
        assert(Run.Now!=Now || (Run.Ready() && !*Run.Say().Id));
    }
}

void Courtesy()
{
    using enum C::Phase;
    C::Take V;
    for (bool Whole:{false,true})
    {
        V.Whole=Whole;
        Scene(V,Entry,{{Whole ? "m55_kept":"m55_loss",Anton},{"m55_children",T},{"m55_inside",U}});
    }
    Scene(V,Blackout,{{},{"m55_stairs",T}});
    Scene(V,Listen,{{"m55_hit",U},{"m55_leg",Guard}});
    V.Pick=1;
    Scene(V,Slip,{{"m55_again",U}});
    Scene(V,Help,{{"m55_hold",U},{"m55_first",Guard},{"m55_anton",T},{"m55_tell",Guard}});
    V.Pick=2;
    Scene(V,Leave,{{"m55_move",Anton},{"m55_wait",Guard},{"m55_really",T},{"m55_cashier",U}});
}

void Brace()
{
    using enum B::Phase;
    B::Take V;
    for (bool Help:{false,true})
    {
        V.GuardHelp=Help;
        Scene(V,Entry,{{Help ? "m56_warn":"m56_motor",Help ? Guard:U},{"m56_two",T},{"m56_mine",U}});
    }
    Scene(V,Fall,{{},{}});
    V.Pick=1;
    Scene(V,Result,{{"m56_grip",U},{"m56_line",T}});
    V.Pick=2;
    Scene(V,Result,{{"m56_bag",Anton},{"m56_jam",U}});
    V.Buddy=true;
    Scene(V,Result,{{"m56_show",Buddy},{"m56_together",U}});
    V.Priority=1;
    Scene(V,First,{{"m56_counter",U},{"m56_heel",Cashier}});
    Scene(V,Second,{{"m56_bend",T},{"m56_out",Elder}});
    V.Priority=2;
    Scene(V,First,{{"m56_bend",T},{"m56_walk",Elder}});
    Scene(V,Second,{{"m56_counter",U},{"m56_clear",Cashier}});
    Scene(V,Exit,{{"m56_hand",T},{"m56_count",U}});
}

void Eight()
{
    using enum E::Phase;
    E::Take V;
    for (int I:{0,1,2})
    {
        V.First=I;
        Scene(V,Entry,{{I==1 ? "m57_shoe":I==2 ? "m57_seat":"m57_both",U},{"m57_noise",T},{"m57_box",U}});
    }
    Scene(V,Lead,{{"m57_two",T}});
    V.Bar=1;
    Scene(V,Lead,{{"m57_half",T}});
    for (int I:{1,2})
    {
        V.Misses=I;
        Scene(V,Slip,{{I==1 ? "m57_hear":"m57_again",U},{"m57_here",T}});
    }
    Scene(V,Lead,{{"m57_slow",T}});
    for (bool Bag:{false,true}) for (bool Seen:{false,true})
    {
        V.BagLost=Bag;V.Witness=Seen;
        Scene(V,Reply,{{"m57_cross",U},{Bag ? "m57_return":"m57_wait",Distant},{Seen ? "m57_shot":"m57_told",T}});
    }
    V.Pick=1;
    Scene(V,Wait,{{"m57_hurry",U},{"m57_person",T},{"m57_hand",Distant}});
    V.Pick=2;
    Scene(V,Leave,{{"m57_call",U},{"m57_friend",T},{"m57_keys",U}});
}

void Escape()
{
    using enum X::Event;
    for (bool Swapped:{false,true})
    {
        const auto Event=[&](X::Event Cue,Slot At)
        {
            const auto Render=[&](auto Read){return X::Dialogue::Render(Cue,Swapped,Read);};
            const auto Captions=Check(Render,X::Foley::Sound(Cue,Swapped),2400,{At});
            for (const int Hz:{30,60,120})
            {
                X::Run Run;
                Run.Speak(Cue);
                const X::Order Trip{1,0,Swapped};
                const X::Reading Book{};
                for (int I=0;I<Hz*24/10;++I)
                {
                    assert(Run.Playing==Cue && At.Speaker.Who==X::Who(Run.Playing));
                    assert(Captions[0]==X::Line(Run.Playing));
                    Run.Tick(1./Hz,Trip,Book);
                }
                assert(!Run.Speaking());
            }
        };
        const Route Tsarev{"Tsarev","ЦАРЁВ",Swapped ? 51:64,Swapped ? 64:51};
        const Route Utug{"Utug","УТЮГ",Swapped ? 64:51,Swapped ? 51:64};
        Event(Start,{"m58_drive",Tsarev});
        Event(Keys,{"m58_keys",Utug});
        Event(Witness,{"m58_witness",Utug});
        Event(All,{"m58_all",Utug});
        Event(Yard,{"m58_yard",Utug});
        Event(Bypass,{"m58_far",Utug});
        Event(Near,{"m58_near",Utug});
        Event(Seen,{"m58_seen",Tsarev});
        Event(Slow,{"m58_slow",Utug});
        Event(Switch,{"m58_switch",Utug});
        Event(Lost,{"m58_lost",Tsarev});
        Event(Found,{"m58_found",Tsarev});
        Event(Clear,{"m58_clear",Tsarev});
        Event(Arrive,{"m58_bag",Roma});
    }
}

void Fund()
{
    using enum F::Phase;
    F::Take V;
    for (int Yard:{0,1,2})
    {
        V.Yard=Yard;
        Scene(V,Entry,{{Yard==1 ? "m59_lenin":Yard==2 ? "m59_kalinin":"m59_count",Yard ? Call:TableU},
            {"m59_home",TableT},{"m59_question",TableU}});
    }
    V.Item=2;
    Scene(V,Inspect,{{"m59_key",TableU},{"m59_hall",TableT}});
    V.Item=1;V.Pick=1;
    for (bool AntonLeft:{false,true}) for (bool Lost:{false,true}) for (bool Paid:{false,true})
    {
        V.LeftAnton=AntonLeft;V.BagLost=Lost;V.BusPaid=Paid;
        Scene(V,Inspect,{{AntonLeft ? "m59_anton":Lost ? "m59_bag":Paid ? "m59_bus":"m59_whole",TableT},
            {AntonLeft ? "m59_wait":"m59_money",TableU}});
        const bool Enough=2*int(AntonLeft)+int(Lost)+int(Paid)<=2;
        assert((V.Amount()>=2000000)==Enough);
        Scene(V,Review,{{Enough ? "m59_enough":"m59_short",TableU},{Enough ? "m59_both":"m59_plan",TableT}});
    }
    Scene(V,Answer,{{"m59_keep",TableT},{"m59_demo",TableU},{"m59_duo",TableT}});
    V.Pick=2;
    Scene(V,Answer,{{"m59_buy",TableT},{"m59_stage",TableU},{"m59_weld",TableT}});
    Scene(V,Review,{{"m59_bill",TableU},{"m59_equal",TableT}});
    V.Rally=true;V.Pick=3;
    Scene(V,Answer,{{"m59_share",TableT},{"m59_board",TableU},{"m59_bpan",TableT}});
    Scene(V,Review,{{"m59_bill",TableU},{"m59_equal",TableT}});
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    Load(argc>1 ? argv[1]:"");
    Courtesy();
    Brace();
    Eight();
    Escape();
    Fund();
    assert(Heard.size()==Clips.size());
    if (argc==3)
    {
        const std::filesystem::path Out=argv[2];
        if (Out.extension()!=".s16" || std::filesystem::exists(Out)) return 2;
        C::Take V;
        V.Whole=true;V.Pick=1;V.Cut(C::Phase::Help);
        const auto Mix=C::Dialogue::Render(V,[](Stereo& Bed,const C::Dialogue::Line& L)
        {
            const auto& PCM=Clips.at(L.Part.Id);
            assert(C::Dialogue::Overlay(Bed,L,PCM.data(),PCM.size()));
        });
        assert(Mix.size()==8*96000);
        std::ofstream File(Out,std::ios::binary);
        File.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(Mix.size()*sizeof(int16_t)));
        File.close();
        if (!File) return 3;
    }
    std::printf("BankVoice %s: %zu clips, %d cues, %d phases, 30/60/120 Hz\n",
        argc>1 ? "PCM":"synthetic",Heard.size(),Lines,Phases);
}
