// Из unreal/ — c++ -std=c++20 -ISource/Posadka35 Tests/LatchVoice.cpp -o LatchVoice
// ./LatchVoice [Content/PosadkaStory/Voices [voices.s16]] — контрольный сигнал или дубли и сведение №43.
#include "ChapterCues.h"
#include "PosadkaChapterSpeech.h"
#include "PosadkaLatchSound.h"
#include "PosadkaSpareSound.h"
#include "PosadkaMountedVoices.h"
#include "PosadkaRetryLine.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <type_traits>

namespace
{
using PosadkaChapterSpeech::Stereo;
using PosadkaChapterCues::Cue;
using Text=std::string_view;
using Bytes=std::vector<uint8_t>;
std::map<Text,Bytes> Clips;
std::set<Text> Keys,Playback,Retries;
std::vector<Text> Played;
Stereo Evidence,Preview[2],Replay[2];
namespace W=PosadkaWall;
namespace L=PosadkaLatch;
namespace S=PosadkaSpare;
namespace X=PosadkaSiding;

void Load(const std::filesystem::path& Root)
{
    for (const auto& Clip:PosadkaMountedVoices::Required)
    {
        const Text File=Clip.Path;
        if (!File.starts_with("43/") && !File.starts_with("44/") && !File.starts_with("45/")) continue;
        auto& Data=Clips[File.substr(3,File.size()-7)];
        if (!Root.empty())
        {
            std::ifstream In(Root/File,std::ios::binary);
            Data.assign(std::istreambuf_iterator<char>(In),{});
            assert(Clip.Matches(Data.data(),int32_t(Data.size())));
            continue;
        }
        // Различимый тестовый сигнал той же длины для каждого ключа.
        uint32_t State=Clip.Adler;
        Data.resize(Clip.Bytes);
        for (size_t I=0;I<Data.size();I+=2)
        {
            State=1664525u*State+1013904223u;
            const auto Sample=uint16_t(int(State>>18)-8192);
            Data[I]=uint8_t(Sample);Data[I+1]=uint8_t(Sample>>8);
        }
    }
    assert(Clips.size()==67);
}

void Gain(Cue C,const Bytes& Data)
{
    C.StartMs=0;
    Stereo Speech(Data.size()*2),Both(Speech.size(),4800);
    assert(PosadkaChapterSpeech::Overlay(Speech,C,Data.data(),Data.size()));
    assert(PosadkaChapterSpeech::Overlay(Both,C,Data.data(),Data.size()));
    int Quiet=4800;
    for (size_t I=0;I<Speech.size();I+=2)
    {
        const int Bed=Both[I]-Speech[I];
        assert(Bed>=1200 && Bed<=4800 && Bed==Both[I+1]-Speech[I+1]);
        Quiet=std::min(Quiet,Bed);
    }
    assert(Quiet==1200 && Both.front()-Speech.front()==4800 && Both.back()-Speech.back()==4800);
}

void SaveCopy(Stereo (&Copies)[2],bool Edited,const Stereo& Actual)
{
    assert(Actual.size()==4*96000 && Played.size()==(Edited ? 1u:2u));
    assert(Played.front()=="m43_protection" && (Edited || Played.back()=="m43_paid"));
    Copies[Edited]=Actual;
}

template<class Take>
void Check(Take V)
{
    const auto Lines=PosadkaChapterCues::Lines(V);
    const double Offset=V.T;
    // В №46 два независимых запуска по 2 с, в №44 одна очередь на 4 с.
    if constexpr (std::is_same_v<Take,X::Take>)
    {
        if (!V.Tape()) return;
        assert(Lines.size()==size_t(!V.Part() || !V.Muted()));
    }
    if constexpr (std::is_same_v<Take,L::Take>)
        if (V.Now==L::Phase::Replay) assert(Lines.size()==(V.Edited ? 1u:2u));
    static std::set<std::string> Seen;
    std::string Event=std::to_string(int(V.Now))+"/"+std::to_string(int(Offset));
    for (const auto& C:Lines) Event+="/"+std::string(C.Key);
    if (!Seen.insert(Event).second) return;
    Played.clear();
    Stereo Before,Actual;
    if constexpr (std::is_same_v<Take,W::Take>)
    {
        Before=Sound(V.Sound());
        Actual=PosadkaChapterSpeech::Wall(Before,V,V.Sound());
        if (V.Now==W::Phase::Voices) Evidence=Actual;
        if (V.Now==W::Phase::Preview)
        {
            assert(V.Pick==1 || V.Pick==2);
            SaveCopy(Preview,V.Pick==2,Actual);
        }
    }
    else if constexpr (std::is_same_v<Take,L::Take>)
    {
        if (V.Now==L::Phase::Replay)
        {
            const auto E=V.Edited ? W::Event::Edit:W::Event::Full;
            Before=Sound(E);
            Actual=PosadkaChapterSpeech::Wall(Before,{},E);
            SaveCopy(Replay,V.Edited,Actual);
        }
        else
        {
            Before=Sound(V.Sound(),V.Neighbour);
            Actual=PosadkaChapterSpeech::Play(Before,V);
        }
    }
    else
    {
        if constexpr (std::is_same_v<Take,S::Take>) Before=Sound(V.Sound(),V.Jammed);
        else Before=Sound(ChapterCueTests::Event(V));
        Actual=PosadkaChapterSpeech::Play(Before,V);
    }
    assert(Played.size()==Lines.size() && Actual.size()==Before.size());
    if constexpr (!std::is_same_v<Take,X::Take>)
        if (V.Now==decltype(V.Now)::Miss)
        {
            assert(Played.size()==1 && Actual.size()==96*PosadkaChapters::RetryLine::WorkshopMs);
            Retries.insert(Played.front());
        }
    size_t Previous=0,Index=0;
    for (const auto& C:Lines)
    {
        assert(Played[Index++]==C.Key);
        const auto& Data=Clips.at(C.Key);
        if (Keys.insert(C.Key).second) Gain(C,Data);
        const size_t Begin=C.StartMs*96,End=Begin+Data.size()*2;
        assert(Begin>=Previous && End<=Before.size());
        Previous=End;
        for (int Hz:{30,60,120})
            for (int Frame=0;Frame*48000<int(Data.size())*Hz;++Frame)
            {
                V.T=Offset+C.StartMs*.001+double(Frame)/Hz;
                assert(Text(V.Line())==C.Text && Text(PosadkaChapterCues::Detail::Actor(V))==C.Speaker);
            }
        const Text Role=C.Speaker;
        const PosadkaConvoy::Dialogue::Line Mic{{},C.Key,C.Speaker,C.Text,C.StartMs,C.LimitMs,
            Role=="Utug" ? 53:58,Role=="Tsarev" ? 53:58};
        const bool Tape=std::is_same_v<Take,X::Take> || (std::is_same_v<Take,L::Take> && C.Chapter==43) ||
            (std::is_same_v<Take,W::Take> && (Role=="Viper" || Role=="Dyusha"));
        if (Tape)
        {
            Playback.insert(C.Key);
            auto Dry=Before;
            assert(PosadkaConvoy::Dialogue::Mix(Dry,Mic,Data.data(),Data.size()));
            assert(PosadkaOpenAir::Dialogue::Transmit(Before,Mic,Data.data(),Data.size(),
                PosadkaOpenAir::Dialogue::Link::Playback));
            assert(Dry!=Before);
        }
        else assert(PosadkaConvoy::Dialogue::Mix(Before,Mic,Data.data(),Data.size()));
    }
    // Побайтовое сравнение целой очереди защищает и паузу вместо вырезанного голоса.
    assert(Before==Actual);
}
}

bool PosadkaChapterSpeech::Read(Stereo& Bed,const Cue& C)
{
    Played.push_back(C.Key);
    const auto& Data=Clips.at(C.Key);
    const auto Before=Bed;
    assert(!Overlay(Bed,C,nullptr,0) && Bed==Before);
    assert(!Overlay(Bed,C,Data.data(),Data.size()-1) && Bed==Before);
    return Overlay(Bed,C,Data.data(),Data.size());
}

int main(int Argc,char** Argv)
{
    if (Argc>3 || (Argc>1 && !*Argv[1])) return 2;
    Load(Argc>=2 ? Argv[1]:"");
    ChapterCueTests::Visit([](const auto& V)
    {
        using Take=std::decay_t<decltype(V)>;
        if constexpr (std::is_same_v<Take,W::Take> || std::is_same_v<Take,L::Take> ||
                      std::is_same_v<Take,S::Take> || std::is_same_v<Take,X::Take>) Check(V);
    });
    assert(Keys.size()==67 && Evidence.size()==8*96000);
    assert((Retries==std::set<Text>{"m43_retry","m44_retry","m45_miss_help"}));
    for (bool Edited:{false,true}) assert(!Preview[Edited].empty() && Preview[Edited]==Replay[Edited]);
    assert(Preview[0]!=Preview[1]);
    assert((Playback==std::set<Text>{"m43_protection","m43_paid"}));
    std::printf("43–45 + 46 replays / %s / 67 keys, 2 playback, 65 direct / 2 of 2 copies match / 25%% bed at maximum duck / 30, 60, 120 Hz\n",
        Argc>=2 ? "mounted PCM":"test signal");
    if (Argc==3)
    {
        std::ofstream File(Argv[2],std::ios::binary);
        File.write(reinterpret_cast<const char*>(Evidence.data()),std::streamsize(2*Evidence.size()));
        File.close();
        if (!File) return 1;
    }
}
