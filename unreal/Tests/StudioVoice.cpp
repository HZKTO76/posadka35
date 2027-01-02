// Из unreal/ — c++ -std=c++20 -O2 -ISource/Posadka35 Tests/StudioVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o StudioVoice
// ./StudioVoice [Content/PosadkaStory/Voices] — без пути используем сигнал длины принятого дубля.
// Необязательный второй путь сохраняет первые 8 с ответа по договору в s16le, 48 кГц, стерео.
#include "PosadkaContractLines.h"
#include "PosadkaStudioLines.h"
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
namespace C=PosadkaContract;
namespace W=PosadkaWindow;
namespace S=PosadkaStudio;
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
        // Для проверки из git без распаковки: "-" принимает подряд PCM реестра №48 (m48_both), №49–51.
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
        if (Path=="48/m48_both.pcm" || Path.starts_with("49/") ||
            Path.starts_with("50/") || Path.starts_with("51/")) Read(L);
    }
    assert(Clips.size()==83);
    if (Root=="-") assert(std::cin.good() && std::cin.peek()==EOF);
}

// Кто виден в субтитре, откуда слышен голос и куда он направлен в стереопаре.
struct Route {Text Who;int Left,Right;};
constexpr Route T{"ЦАРЁВ",60,56},U{"УТЮГ",55,60},A{"АНТОН",55,58},
    P{"ЗАПИСЬ",60,56},V{"ВИКА",50,62},R{"ВИКТОРИЯ",59,59};
struct Slot {Text Key;Route Speaker;};

void Reference(Stereo& Out,const Slot& At,int Ms,const Bytes& Data)
{
    const auto [Who,L,H]=At.Speaker;
    const Speech::Line Mic{{},At.Key.data(),"","",Ms,2000,L,H};
    if (Who==P.Who || Who==V.Who || Who==R.Who)
    {
        const auto Via=Who==P.Who ? Air::Link::Playback:Who==V.Who ? Air::Link::Phone:Air::Link::Monitor;
        assert(Air::Transmit(Out,Mic,Data.data(),Data.size(),Via));
    }
    else assert(Speech::Mix(Out,Mic,Data.data(),Data.size()));
}

template<class Take,class Phase>
void Check(Take Scene,Phase Now,std::initializer_list<Slot> Script,Phase Cancel=Phase::Idle)
{
    Scene.Cut(Now);
    const auto Render=[&](auto Loader)
    {
        if constexpr (std::is_same_v<Take,C::Take>) return C::Dialogue::Render(Scene,Loader);
        else if constexpr (std::is_same_v<Take,W::Take>) return W::Dialogue::Render(Scene,Loader);
        else return S::Dialogue::Render(Scene,nullptr,Loader);
    };
    const auto Dry=Render([](Stereo& Out,const auto& L){return Overlay(Out,L,nullptr,0);});
    if constexpr (std::is_same_v<Take,C::Take>) assert(Dry==C::Foley::Sound(Scene));
    else if constexpr (std::is_same_v<Take,W::Take>) assert(Dry==W::Foley::Sound(Scene));
    else assert(Dry==S::Foley::Sound(Scene));
    assert(Dry.size()==Script.size()*2000*96);
    auto Expected=Dry;
    Stereo SpeechOnly(Dry.size());
    std::vector<Text> Captions(Script.size());
    const auto Mixed=Render([&](Stereo& Out,const auto& L)
    {
        assert(L.StartMs>=0 && L.StartMs%2000==0);
        const auto Index=size_t(L.StartMs/2000);
        assert(Index<Script.size() && Captions[Index].empty());
        const auto& At=Script.begin()[Index];
        assert(!At.Key.empty());
        if constexpr (std::is_same_v<Take,S::Take>)
        {
            assert(At.Key==L.Part.Id);
            Captions[Index]=L.Part.Text;
        }
        else
        {
            assert(At.Key==L.Part.Key);
            Captions[Index]=L.Text;
        }
        assert(!Captions[Index].empty());
        const auto& Data=Clips.at(At.Key);
        assert(Overlay(Out,L,Data.data(),Data.size()));
        Reference(Expected,At,L.StartMs,Data);
        Reference(SpeechOnly,At,L.StartMs,Data);
        Heard.insert(At.Key);
        ++Lines;
        return true;
    });
    assert(Mixed==Expected);
    // Потеря одного дубля оставляет его субтитр и не смещает следующую реплику.
    const auto First=std::find_if(Script.begin(),Script.end(),[](Slot L){return !L.Key.empty();});
    assert(First!=Script.end());
    const int MissingMs=int(First-Script.begin())*2000;
    const auto Partial=Render([&](Stereo& Out,const auto& L)
    {
        const auto Index=size_t(L.StartMs/2000);
        if constexpr (std::is_same_v<Take,S::Take>) assert(Captions[Index]==L.Part.Text);
        else assert(Captions[Index]==L.Text);
        if (L.StartMs==MissingMs) return Overlay(Out,L,nullptr,0);
        const auto& Data=Clips.at(Script.begin()[Index].Key);
        return Overlay(Out,L,Data.data(),Data.size());
    });
    std::copy_n(Dry.begin()+MissingMs*96,2000*96,Expected.begin()+MissingMs*96);
    assert(Partial==Expected);
    // Тишина и шумы между репликами, полная длина дубля до смены фазы.
    size_t Start=0;
    for (const auto& At:Script)
    {
        const auto End=Start+(At.Key.empty() ? 0:2*Clips.at(At.Key).size());
        const auto Next=Start+2000*96;
        assert(End<=Next);
        if (!At.Key.empty())
        {
            // Вычитаем голос, сведённый на нулевом фоне. На участках речи
            // фон должен опускаться до 25%, возвращаясь без инверсии и клиппинга.
            int Quiet=0;
            for (size_t J=Start;J<End;++J)
            {
                assert(Mixed[J]>-32768 && Mixed[J]<32767);
                const int Background=int(Mixed[J])-SpeechOnly[J];
                assert(Background>=std::min(Dry[J]/4,int(Dry[J])) &&
                       Background<=std::max(Dry[J]/4,int(Dry[J])));
                if (std::abs(Dry[J])>=8 && std::abs(SpeechOnly[J])>=50 && Background==Dry[J]/4) ++Quiet;
            }
            assert(Quiet>480);
        }
        assert(std::equal(Dry.begin()+End,Dry.begin()+Next,Mixed.begin()+End));
        Start=Next;
    }

    for (const int Hz:{30,60,120})
    for (const int Press:{-1,0,2*Hz-1})
    {
        if (Press>=0 && Cancel==Phase::Idle) continue;
        auto Run=Scene;
        for (int Frame=0;Frame<int(Script.size())*2*Hz;++Frame)
        {
            const auto Index=Frame/(2*Hz);
            const auto& At=Script.begin()[Index];
            assert(Run.Now==Now && Text(Run.Who())==At.Speaker.Who);
            if (!At.Key.empty()) assert(Captions[Index]==Run.Line());
            Run.Advance(1./Hz,Frame==Press ? 1:0,false);
        }
        if (Press>=0) assert(Run.Now==Cancel);
        else if (Now==Phase::Review) assert(Run.Ready() && !*Run.Who());
        else assert(Run.Now!=Now || !*Run.Who());
    }
    ++Phases;
}

void Contract()
{
    using enum C::Phase;
    C::Take B;
    B.Public=true;
    Check(B,Entry,{{"m49_door",A},{"m49_parking",U},{"m49_hurry",A}});
    Check(B,Read,{{"m49_fine",U},{"m49_insert",A}});
    Check(B,Case,{{"m49_copy",A},{"m49_no_copy",U}});
    Check(B,Tape,{{"m48_both",P},{"m49_solo",U}});
    Check(B,Stamp,{{"m49_stamp",A},{}});
    Check(B,Miss,{{"m49_retry",U}},Choose);
    Check(B,Seal,{{"m49_paid",A},{"m49_shake",U}});
    for (int I=1;I<=3;++I)
    {
        B.Pick=I;
        B.Stamped=I==1;
        Check(B,Answer,{{I==1 ? "m49_wait":I==2 ? "m49_commit":"m49_lines",U},
            {I==1 ? "m49_read":I==2 ? "m49_remember":"m49_forgot",I==2 ? A:T},
            {B.Stamped ? "m49_zero":"m49_late",A},{"m49_reader",U},{"m49_club",A}});
        Check(B,Review,{{I==2 ? "m49_tell":"m49_keep",I==2 ? U:T}},Desk);
    }
}

void Window()
{
    using enum W::Phase;
    W::Take B;
    Check(B,Proof,{{"m50_amount",T},{"m50_zeros",U},{"m50_cartel",V},{"m50_bank",T}});
    for (int I=1;I<=3;++I)
    {
        B.Deal=B.Pick=I;
        B.Stamped=I==1;
        B.Row=I==1 ? 2:0;
        Check(B,Entry,{{"m50_window",V},{I==1 ? "m50_read":I==2 ? "m50_signature":"m50_public",T},
            {I==1 ? "m50_other":I==2 ? "m50_sound":"m50_pair",U},{B.Stamped ? "m50_stamp":"m50_compare",T}});
        Check(B,Ticket,{{I==1 ? "m50_ticket14":I==2 ? "m50_ticket35":"m50_ticket71",V},{"m50_fee",U}});
        Check(B,Wrong,{{I==1 ? "m50_sum":"m50_millions",T},{"m50_number",U}});
        Check(B,Answer,{{I==1 ? "m50_seen":I==2 ? "m50_knew":"m50_air",T},
            {I==1 ? "m50_ours":I==2 ? "m50_here":"m50_names",U},
            {"m50_radio",V},{I==3 ? "m50_live":"m50_disc",T}});
        Check(B,Review,{{"m50_bring",V},{I==1 ? "m50_go":I==2 ? "m50_later":"m50_call",U}},Choose);
    }
}

void Studio()
{
    using enum S::Phase;
    S::Take B;
    Check(B,Miss,{{"m51_late",R}},Cue);
    Check(B,Mix,{{},{},{"m51_offer",V},{"m51_one",V}});
    for (int I=1;I<=3;++I)
    {
        B.Deal=I;
        Check(B,Entry,{{I==1 ? "m51_key":I==2 ? "m51_alone":"m51_live",U},
            {I==2 ? "m51_stay":"m51_two",T},{"m51_booth",R},{"m51_split",T}});
        B.Friend=I!=1;
        B.Coin=I==2;
        Check(B,Listen,{{},{I==1 ? "m51_voice":I==2 ? "m51_coin":"m51_gate",I==1 ? T:U}});
        B.Deal=I==3 ? 2:1;
        B.Pick=I;
        Check(B,Answer,{{I==1 ? "m51_all":I==2 ? "m51_mine":"m51_sorry",T},
            {I==1 ? "m51_first":I==2 ? "m51_cut":"m51_heard",U},
            {"m51_share",R},{I==3 ? "m51_names":"m51_price",T}});
        Check(B,Review,{{"m51_stop",R},{I==2 ? "m51_solo":"m51_agree",U}},Choose);
    }
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    Load(argc>1 ? argv[1]:"");
    Contract();
    Window();
    Studio();
    assert(Heard.size()==Clips.size());
    if (argc==3)
    {
        // ContractReview, план 1, от 28,5 до 36,5 с. Экспортируем из того
        // же микшера, включая шорох бумаги, дверь и шум помещения.
        C::Take Scene;
        Scene.Stamped=true;Scene.Pick=1;Scene.Cut(C::Phase::Answer);
        const auto Track=C::Dialogue::Render(Scene,[](Stereo& Out,const auto& L)
        {
            const auto& Data=Clips.at(L.Part.Key);
            return C::Dialogue::Overlay(Out,L,Data.data(),Data.size());
        });
        assert(Track.size()==10*96000);
        std::ofstream File(argv[2],std::ios::binary);
        File.write(reinterpret_cast<const char*>(Track.data()),8*96000*sizeof(int16_t));
        File.close();
        if (!File) return 1;
    }
    std::printf("StudioVoice %s: %zu clips, %d cues, %d phases, 30/60/120 Hz\n",
        argc>1 ? "PCM":"synthetic",Heard.size(),Lines,Phases);
}
