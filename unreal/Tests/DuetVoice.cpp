// Из unreal/ — c++ -std=c++20 -ISource/Posadka35 Tests/DuetVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o DuetVoice
// ./DuetVoice [Content/PosadkaStory/Voices [read.s16]] — проверка сигнала или дублей и экспорт фрагмента №42.
#include "ChapterCues.h"
#include "PosadkaChapterSpeech.h"
#include "PosadkaDuetSound.h"
#include "PosadkaLetterSound.h"
#include "PosadkaMountedVoices.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <type_traits>

namespace
{
using PosadkaChapterSpeech::Stereo;
using PosadkaChapterCues::Cue;
using PosadkaOpenAir::Dialogue::Link;
using Text=std::string_view;

std::vector<uint8_t> Samples(const std::filesystem::path& Root,const Cue& L)
{
    const auto Path=std::to_string(L.Chapter)+"/"+L.Key+".pcm";
    for (const auto& Clip:PosadkaMountedVoices::Required)
        if (Path==Clip.Path)
        {
            assert(Clip.Bytes<=L.LimitMs*48);
            if (!Root.empty())
            {
                std::ifstream Input(Root/Path,std::ios::binary);
                const std::vector<uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
                assert(Clip.Matches(Data.data(),int32_t(Data.size())));
                return Data;
            }
            // Широкополосный тестовый сигнал той же длины. В игру не попадает.
            std::vector<uint8_t> Data(Clip.Bytes);
            uint32_t State=35;
            for (size_t I=0;I<Data.size();I+=2)
            {
                State=1664525u*State+1013904223u;
                const uint16_t X=uint16_t(int(State>>18)-8192);
                Data[I]=uint8_t(X);Data[I+1]=uint8_t(X>>8);
            }
            return Data;
        }
    assert(false);
    return {};
}

// Разность двух сведений убирает сам голос. По остатку измеряем фон
// независимо от панорамы, амплитуды записи и способа её передачи.
void CheckDuck(Cue L,const std::vector<uint8_t>& Data)
{
    L.StartMs=0;
    Stereo Voice(2*Data.size()),Both(2*Data.size(),4800);
    assert(PosadkaChapterSpeech::Overlay(Voice,L,Data.data(),Data.size()));
    assert(PosadkaChapterSpeech::Overlay(Both,L,Data.data(),Data.size()));
    int Quiet=4800;
    for (size_t I=0;I<Voice.size();I+=2)
    {
        const int Gain=Both[I]-Voice[I];
        assert(Gain>=1200 && Gain<=4800 && Both[I+1]-Voice[I+1]==Gain);
        Quiet=std::min(Quiet,Gain);
    }
    assert(Quiet==1200 && Both.front()-Voice.front()==4800 && Both.back()-Voice.back()==4800);
}

std::set<Text> Keys,HandsFree,Playback;
template<class Take>
void Check(Take V,const std::filesystem::path& Root)
{
    const auto Cues=PosadkaChapterCues::Lines(V);
    if (Cues.empty()) return;
    static std::set<std::string> Events;
    std::string Event=std::to_string(int(V.Sound()));
    for (const auto& L:Cues) Event+="/"+std::string(L.Key);
    if (!Events.insert(Event).second) return;
    auto Actual=Sound(V.Sound());
    if (V.Now==decltype(V.Now)::Miss)
        assert(Actual.size()==96*PosadkaChapters::RetryLine::EventMs);
    int Last=0;
    for (const auto& L:Cues)
    {
        V.T=L.StartMs*.001;
        const auto Data=Samples(Root,L);
        if (Keys.insert(L.Key).second) CheckDuck(L,Data);
        const auto Before=Actual;
        assert(!PosadkaChapterSpeech::Overlay(Actual,L,nullptr,0) && Actual==Before);
        assert(!PosadkaChapterSpeech::Overlay(Actual,L,Data.data(),Data.size()-1) && Actual==Before);
        assert(PosadkaChapterSpeech::Overlay(Actual,L,Data.data(),Data.size()));
        const int Begin=L.StartMs*96,End=Begin+int(Data.size())*2;
        assert(Begin>=Last && End<=int(Actual.size()));
        assert(std::equal(Actual.begin(),Actual.begin()+Begin,Before.begin()));
        assert(std::equal(Actual.begin()+End,Actual.end(),Before.begin()+End));
        Last=End;
        for (int Hz:{30,60,120})
            for (int I=0;I*48000<int(Data.size())*Hz;++I)
            {
                V.T=L.StartMs*.001+double(I)/Hz;
                assert(Text(V.Line())==L.Text && Text(PosadkaChapterCues::Detail::Actor(V))==L.Speaker);
            }
        const Text Role=L.Speaker;
        const PosadkaConvoy::Dialogue::Line Mic{{},L.Key,L.Speaker,L.Text,L.StartMs,L.LimitMs,
            Role=="Utug" ? 53:58,Role=="Tsarev" ? 53:58};
        auto Direct=Before;
        assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
        if constexpr (std::is_same_v<Take,PosadkaDuet::Take>)
        {
            const bool Call=V.Now==PosadkaDuet::Phase::Call;
            const bool Tape=Text(V.Who())=="ЗАПИСЬ";
            if (Call || Tape)
            {
                (Call ? HandsFree:Playback).insert(L.Key);
                auto Ref=Before;
                assert(PosadkaOpenAir::Dialogue::Transmit(Ref,Mic,Data.data(),Data.size(),
                    Call ? Link::HandsFree:Link::Playback));
                assert(Actual==Ref && Actual!=Direct);
                continue;
            }
        }
        assert(Actual==Direct);
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc<1 || Argc>3 || (Argc==3 && !*Argv[1])) return 2;
    ChapterCueTests::Visit([&](const auto& V)
    {
        using Take=std::decay_t<decltype(V)>;
        if constexpr (std::is_same_v<Take,PosadkaDuet::Take> || std::is_same_v<Take,PosadkaMothersYard::Take>)
            Check(V,Argc>=2 ? Argv[1]:"");
    });
    assert(Keys.size()==63);
    assert((HandsFree==std::set<Text>{"m41_phone_private","m41_phone_stage"}));
    assert((Playback==std::set<Text>{"m41_recorded"}));
    std::printf("41–42 / %s / 63 keys, 2 hands-free, 1 playback, 60 direct / 25%% bed at maximum duck / 30, 60, 120 Hz\n",
        Argc>=2 ? "mounted PCM":"test signal");
    // Только из набора проверенных исходных дублей. Отрезок ровно от
    // первого кадра разговора до смены события на Key, без рамп и склеек.
    if (Argc==3)
    {
        namespace X=PosadkaMothersYard;
        X::Take V;
        V.Pick=3;V.Joint=true;V.Fire=true;
        V.Cut(X::Phase::Talk);
        auto Mix=X::Foley::Sound(V.Sound());
        const auto Lines=PosadkaChapterCues::Lines(V);
        assert(Lines.size()==4 && Mix.size()==8*96000);
        for (const auto& L:Lines)
        {
            const auto Data=Samples(Argv[1],L);
            if (!PosadkaChapterSpeech::Overlay(Mix,L,Data.data(),Data.size())) return 1;
            std::printf("%d ms  %s  %s\n",L.StartMs,L.Speaker,L.Text);
        }
        std::ofstream File(Argv[2],std::ios::binary);
        File.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(2*Mix.size()));
        File.close();
        if (!File) return 1;
    }
}
