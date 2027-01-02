// Из unreal/ — c++ -std=c++20 -O2 -ISource/Posadka35 Tests/OpenAirVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o OpenAirVoice
// ./OpenAirVoice [Content/PosadkaStory/Voices] — сигнал той же длины или точные PCM из игры.
#include "PosadkaChapterSpeech.h"
#include "PosadkaSidingSound.h"
#include "PosadkaConvoy.h"
#include "PosadkaMountedVoices.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

namespace
{
namespace S=PosadkaSiding;
namespace C=PosadkaConvoy;
namespace A=PosadkaOpenAir;
namespace D=C::Dialogue;
using PosadkaChapterSpeech::Stereo;
using Text=std::string_view;
using Bytes=std::vector<uint8_t>;
using Clip=PosadkaMountedVoices::Take;
std::map<Text,Bytes> Clips;
std::set<Text> Heard;
std::vector<Text> Queue;
bool Missing=false;

// Семь архивных записей №47 предшествуют общему реестру принятых голосов.
constexpr Clip Archive[]={
    {"47/start.pcm",169584,0x615ebf17u},{"47/swap.pcm",100704,0x356215eau},
    {"47/breakdown.pcm",99360,0xc56ec9c9u},{"47/rescue.pcm",144432,0xdd33f90cu},
    {"47/solo.pcm",103248,0x60672889u},{"47/crew.pcm",77328,0x3ae40202u},
    {"47/finish.pcm",34992,0x6b533c5fu}
};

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
        // Для проверки из git без распаковки: "-" принимает подряд PCM реестра и Archive.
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
        if (Path.starts_with("46/") || Path.starts_with("47/") || Path.starts_with("48/") ||
            Path=="43/m43_paid.pcm" || Path=="43/m43_protection.pcm") Read(L);
    }
    for (const auto& L:Archive) Read(L);
    assert(Clips.size()==66);
    if (Root=="-") assert(std::cin.good() && std::cin.peek()==EOF);
}

void Mix(Stereo& Expected,const D::Line& L,bool Tape=false)
{
    const auto& Data=Clips.at(L.Key);
    const auto Dry=Expected;
    assert(D::Mix(Expected,L,Data.data(),Data.size()));
    if (Tape)
    {
        const auto Live=Expected;
        Expected=Dry;
        assert(A::Dialogue::Transmit(Expected,L,Data.data(),Data.size(),A::Dialogue::Link::Playback));
        assert(Live!=Expected);
    }
    const size_t First=L.StartMs*96,End=First+2*Data.size();
    assert(End<=Expected.size() && Expected!=Dry);
    assert(std::equal(Dry.begin(),Dry.begin()+First,Expected.begin()));
    assert(std::equal(Dry.begin()+End,Dry.end(),Expected.begin()+End));
    Heard.insert(L.Key);
}

void Siding(S::Take V,S::Event E,std::initializer_list<Text> Keys)
{
    const auto Bed=S::Foley::Sound(E);
    Missing=true;
    assert(PosadkaChapterSpeech::Play(Bed,V)==Bed);
    Missing=false;
    Queue.clear();
    const auto Track=PosadkaChapterSpeech::Play(Bed,V);
    assert(Queue==std::vector<Text>(Keys));
    auto Expected=Bed;
    size_t I=0;
    const double Base=V.T;
    for (const auto& L:PosadkaChapterCues::Lines(V))
    {
        assert(L.StartMs==int(I++)*2000 && L.LimitMs==(V.Tape() ? 1900:1920));
        const Text Role=L.Speaker;
        Mix(Expected,{{},L.Key,L.Speaker,L.Text,L.StartMs,L.LimitMs,Role=="Utug" ? 53:58,
                      Role=="Tsarev" ? 53:58},V.Tape());
        for (int Hz:{30,60,120})
            for (int F=0;F*48000<int(Clips.at(L.Key).size())*Hz;++F)
            {
                V.T=Base+.001*L.StartMs+double(F)/Hz;
                assert(Role==PosadkaChapterCues::Detail::Actor(V) && Text(L.Text)==V.Line());
            }
    }
    assert(Expected==Track);
}

void Crossing()
{
    using P=S::Phase;
    using E=S::Event;
    S::Take V;
    V.Cut(P::Call);Siding(V,E::Call,{"m46_call_glove","m46_call_mama","m46_call_closer"});
    V.Trusted=true;V.Fight=true;Siding(V,E::Call,{"m46_call_key","m46_call_fight","m46_call_closer"});
    V.Trusted=V.Fight=false;V.Shared=true;
    Siding(V,E::Call,{"m46_call_duty","m46_call_mama","m46_call_closer"});
    for (bool Edit:{false,true})
    {
        V.Edited=Edit;
        V.Cut(P::Hold);Siding(V,E::Hold,{"m46_hold_train",Edit ? "m46_hold_edit":"m46_hold_full"});
        for (int Pick=0;Pick<=2+Edit;++Pick)
        {
            V.Pick=0;V.Cut(P::Choose);V.Advance(.01,Pick,!Pick);
            if (Pick==2) {assert(V.Now==P::Answer);continue;}
            assert(V.Tape() && !V.Part());
            Siding(V,E::Lead,{"m43_protection"});
            for (int Hz:{30,60,120})
            {
                auto At=V;
                for (int F=1;F<2*Hz;++F) At.Advance(1./Hz,0,false);
                auto Stop=At;
                Stop.Advance(1./Hz,2,false);
                if (Pick)
                {
                    assert(Stop.Now==P::Answer && Stop.Pick==2);
                    assert(Text(PosadkaChapterCues::Lines(Stop).front().Key)=="m46_keep_engineer");
                }
                else assert(Stop.Now==P::Preview && Stop.Part()==1);
                At.Advance(1./Hz,0,false);assert(!At.CanStop() && At.Part()==1);
                At.Advance(1./Hz,2,false);assert(At.Tape() && At.Pick==Pick);
            }
            V.T=2.;
            if (Pick==3 || (!Pick && Edit)) Siding(V,E::Gap,{});
            else Siding(V,E::Reply,{"m43_paid"});
        }
    }
    V.Cut(P::Answer);
    V.Pick=1;Siding(V,E::Card,{"m46_card_voice","m46_card_erase","m46_card_anton"});
    V.Pick=2;Siding(V,E::Keep,{"m46_keep_engineer","m46_keep_bpan","m46_keep_deliver"});
    V.Pick=3;Siding(V,E::Number,{"m46_number_memory","m46_number_recall","m46_number_witness"});
}

void Convoy()
{
    using E=D::Event;
    for (int I=0;I<=int(E::Finish);++I)
    {
        const auto Event=E(I);
        const auto Bed=PosadkaSoundcheck::Foley::Sound(Event);
        const auto* Base=D::Find(Event);
        const auto* Intro=D::Intro(Event);
        for (int Driver:{1,2}) for (bool Known:{false,true})
        {
            const auto* Alt=D::Reply(Event,Driver,Known);
            if (Event==E::Swap) assert(Text(Alt->Key)==(Driver==1 ? "m47_ts_wheel":"m47_ut_wheel"));
            if (Event==E::Breakdown) assert(bool(Alt)==Known);
            for (int Fault:{0,1,2,3}) // Полный набор, нет замены, тишина в замене, нет файлов.
            {
                bool Used=true;
                const auto Result=D::Render(Event,Driver,Known,Used,[&](auto& Out,const D::Line& L)
                {
                    const auto& Data=Clips.at(L.Key);
                    if (Fault==3 || (&L==Alt && Fault==1)) return D::Overlay(Out,L,nullptr,0);
                    if (&L==Alt && Fault==2)
                    {
                        const Bytes Silent(Data.size());
                        return D::Overlay(Out,L,Silent.data(),Silent.size());
                    }
                    return D::Overlay(Out,L,Data.data(),Data.size());
                });
                assert(Used==(Alt && !Fault));
                auto Expected=Bed;
                const auto* Reply=Used ? Alt:Base;
                if (Fault!=3 && Reply)
                {
                    if (Intro)
                    {
                        assert(Intro->StartMs+Intro->LimitMs<=Reply->StartMs);
                        Mix(Expected,*Intro);
                    }
                    Mix(Expected,*Reply);
                }
                assert(Expected==Result);
                for (int Hz:{30,60,120})
                {
                    C::Trip V;
                    V.Sound(C::Cue(I+1));V.Recorded=Used;
                    for (int Frame=0;Frame<int(Bed.size()/96000)*Hz;++Frame)
                    {
                        const D::Line* Want=nullptr;
                        if (Intro && Frame*1000>=Hz*Intro->StartMs) Want=Intro;
                        if (Reply && Frame*1000>=Hz*Reply->StartMs) Want=Reply;
                        assert(D::Caption(Event,Driver,Known,V.Recorded,V.T)==Want);
                        V.Tick(1./Hz);
                    }
                    assert(V.Playing==C::Cue::None && !V.Recorded);
                }
            }
        }
    }
}

void Stage(A::Take V,A::Phase P,std::initializer_list<Text> Keys)
{
    V.Cut(P);
    auto Expected=A::Foley::Sound(V);
    assert(A::Dialogue::Render(V,nullptr,[](auto&,const auto&){return false;})==Expected);
    if (P==A::Phase::Review) Expected.resize(192000);
    Queue.clear();
    const auto Track=A::Dialogue::Render(V,nullptr,[&](auto& Out,const A::Dialogue::Line& L)
    {
        Queue.push_back(L.Part.Key);
        const auto& Data=Clips.at(L.Part.Key);
        assert(L.StartMs==(P==A::Phase::Check ? 2000:int(Queue.size()-1)*2000));
        for (int Hz:{30,60,120})
            for (int F=0;F*48000<int(Data.size())*Hz;++F)
            {
                auto At=V;At.T=.001*L.StartMs+double(F)/Hz;
                assert(At.Speaker()==L.Part.Role && Text(At.Line())==L.Text);
            }
        using R=A::Voice;
        const auto Role=L.Part.Role;
        Mix(Expected,{{},L.Part.Key,A::Dialogue::Actors[int(Role)],L.Text,L.StartMs,2000,
            Role==R::Tsarev ? 60:Role==R::Crowd ? 48:55,
            Role==R::Tsarev ? 56:Role==R::Crowd ? 48:Role==R::Anton ? 58:60});
        return A::Dialogue::Overlay(Out,L,Data.data(),Data.size());
    });
    assert(Queue==std::vector<Text>(Keys) && Track==Expected);
}

void Concert()
{
    using P=A::Phase;
    for (int Hz:{30,60,120})
    {
        for (auto Phase:{P::Miss,P::Review})
        {
            A::Take End;
            End.Deal=1;End.Cut(Phase);
            for (int F=0;F<2*Hz;++F)
            {
                assert(End.Speaker()==(Phase==P::Miss ? A::Voice::Utug:A::Voice::Tsarev));
                End.Advance(1./Hz,0,false);
            }
            assert(End.Speaker()==A::Voice::None && !*End.Who());
            if (Phase==P::Review) assert(End.Ready());
        }
        A::Take Beat;
        Beat.Cut(P::Answer);
        for (int F=0;F<6*Hz;++F)
        {
            const bool Press=F%(2*Hz)==Hz;
            assert(Beat.Now==P::Answer && Beat.Speaker()==A::Voice::None);
            if (Press) assert(Beat.Window() && A::Foley::SignalMs(Beat.Hits)*Hz==F*1000);
            Beat.Advance(1./Hz,0,Press);
        }
        assert(Beat.Now==P::Play && Beat.Hits==3);
    }
    A::Take V;
    Stage(V,P::Entrance,{"m48_engineer","m48_even","m48_verse"});
    V.Single=true;Stage(V,P::Entrance,{"m48_missing","m48_front_row","m48_verse"});
    V.Single=false;V.Tow=true;V.Coin=true;Stage(V,P::Entrance,{"m48_tow","m48_strap","m48_yard"});
    V.Tow=false;V.Pick=1;
    Stage(V,P::Check,{"m48_laptop"});Stage(V,P::Drop,{"m48_tap"});
    Stage(V,P::Answer,{});Stage(V,P::Miss,{"m48_nod"});
    Stage(V,P::Play,{"m48_lower","m48_city","m48_friends","m48_beside"});
    V.Single=true;Stage(V,P::Drop,{"m48_clap"});
    Stage(V,P::Play,{"m48_lower","m48_crowd_city","m48_friends","m48_crowd_city"});
    V.Pick=2;Stage(V,P::Drop,{"m48_ring"});
    Stage(V,P::Play,{"m48_gate","m48_crowd_change","m48_table","m48_crowd_more"});
    V.Single=false;Stage(V,P::Play,{"m48_gate","m48_change","m48_table","m48_more"});
    Stage(V,P::Offer,{"m48_job","m48_disc","m48_decide"});
    V.Deal=1;Stage(V,P::Review,{"m48_both"});
    V.Deal=2;Stage(V,P::Review,{"m48_private"});
}
}

bool PosadkaChapterSpeech::Read(Stereo& Bed,const Cue& L)
{
    Queue.push_back(L.Key);
    if (Missing) return Overlay(Bed,L,nullptr,0);
    const auto& Data=Clips.at(L.Key);
    return Overlay(Bed,L,Data.data(),Data.size());
}

int main(int Argc,char** Argv)
{
    if (Argc>2 || (Argc==2 && !*Argv[1])) return 2;
    Load(Argc==2 ? Argv[1]:"");
    Crossing();Convoy();Concert();
    assert(Heard.size()==Clips.size());
    std::printf("46–48 / %s / %zu voices including 2 playback and 7 archive / interrupts, fallback and captions at 30, 60, 120 Hz\n",
        Argc==2 ? "original PCM":"test signal",Heard.size());
}
