// Необязательные голоса «Двух ключей». Выбор дубля следует за субтитром.
// Оригинальный шумовой и музыкальный микс остаётся на своём компоненте.
#pragma once
#include "PosadkaOpenAirLines.h"
#include "PosadkaEncore.h"
#include "PosadkaFirstTake.h"
#include "PosadkaRescue.h"
#include <optional>
#include <string_view>

namespace PosadkaStory::Keys
{
struct Take
{
    const char* Key;
    const char* Speaker;
    const char* Text;
    int LimitMs;
};

inline constexpr Take Sheet[]={
#include "PosadkaKeysLines.inl"
};

struct Cue
{
    const Take* Part=nullptr;
    double Elapsed=0.;
};

inline Cue Match(const char* Speaker,const char* Text,double Elapsed)
{
    if (!Speaker || !Text || !std::isfinite(Elapsed) || Elapsed< -1.e-6) return {};
    const std::string_view Role(Speaker),Words(Text);
    for (const auto& L:Sheet)
        if (Role==L.Speaker && Words==L.Text && Elapsed<L.LimitMs*.001)
            return {&L,std::max(Elapsed,0.)};
    return {};
}

inline Cue Select(const Campaign& C,const FirstTake& Debut,const Encore& Remix,
                  const Rescue::Signal& Signal,bool Solved,bool Copied)
{
    if (Remix.Open())
    {
        const double T=Remix.Time;
        const double Start=T<3.2 ? 0.:T<6.4 ? 3.2:T<9.4 ? 6.4:14.;
        if (T>=9.4 && T<14.) return {}; // На этом месте звучит сама запись.
        return Match(Name(Remix.Speaker()),Remix.Line(),T-Start);
    }
    if (Debut.Open())
    {
        // Ключ задерживает жест. Звук, как в GarageAudio, идёт дальше.
        const double T=Debut.Time+1.e-6;
        if (T>=6. && T<9.) return {};
        const double Start=T<2. ? 0.:T<4. ? 2.:T<6. ? 4.:9.;
        return Match(Name(Debut.Speaker()),Debut.Line(),Debut.Time+Debut.KeyWait()-Start);
    }
    if (C.Mode!=Phase::Scene || !(C.Time>=0. && C.Time<C.Duration())) return {};
    const auto Plan=CurrentLine(C,Solved,Copied);
    const auto* Text=Signal.Reply(C,Debut.Playback(C,Plan.Words));
    // Две короткие реплики Каспера вместо одной при удачном сигнале.
    // Склейка камеры у колеса в 21,4 с не начинает новую фразу.
    const double Start=Signal.Called && Rescue::Insert(C) && C.Time>=13.66 ?
        13.66:4.*std::floor(C.Time/4.);
    return Match(Plan.Speaker,Text,C.Time-Start);
}

// Удерживаем и отрицательный результат загрузки до следующего плана.
// При повторе той же сцены, пропуске или перемотке читаем с новой метки.
struct Cursor
{
    Cue Last;
    bool Change(Cue Next)
    {
        const double Delta=Next.Elapsed-Last.Elapsed;
        const bool Changed=Last.Part!=Next.Part || Delta< -1.e-6 || Delta>.2;
        Last=Next;
        return Changed;
    }
};

inline bool Size(const Take& L,size_t Bytes)
{
    return Bytes>=4800 && Bytes%2==0 && Bytes<=size_t(L.LimitMs)*48;
}

inline constexpr int Rate=48000;

// У «На спор» фон и реплика играют на разных компонентах. Огибающая
// той же записи, что у микшера №47, отсчитывает время от начала реплики,
// в том числе при возврате в середину слова после потери фокуса.
struct EncoreBed
{
    std::optional<PosadkaConvoy::Dialogue::SpeechEnvelope> Speech;
    size_t Frames=0;

    float Gain(double Elapsed) const
    {
        if (!Speech || !(Elapsed>=0. && Elapsed<double(Frames)/Rate)) return 1.f;
        const auto Frame=size_t(Elapsed*Rate);
        if (Frame<Speech->Lead || Frame>=Frames) return 1.f;
        return 1.f-Speech->Duck(Frame,Frames)/4800.f;
    }
};

inline std::vector<int16_t> Render(Cue At,const uint8_t* Data,size_t Bytes,EncoreBed* Bed=nullptr)
{
    if (Bed) *Bed={};
    if (!At.Part || !(At.Elapsed>=0. && At.Elapsed<At.Part->LimitMs*.001) ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,At.Part->LimitMs)) return {};
    // Один байт входного моно PCM16 24 кГц соответствует одному кадру
    // стерео 48 кГц. Не перезапускаем начало при возврате из меню.
    const size_t Skip=size_t(At.Elapsed*Rate);
    if (Skip>=Bytes) return {};
    const auto& L=*At.Part;
    const std::string_view Role=L.Speaker;
    const int Pan=Role=="Царёв" ? -3:Role=="Утюг" ? 3:0;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Key,L.Speaker,L.Text,0,L.LimitMs,59-Pan,59+Pan};
    std::vector<int16_t> Pcm(Bytes*2);
    if (!PosadkaConvoy::Dialogue::Mix(Pcm,Mic,Data,Bytes)) return {};
    if (Bed)
    {
        Bed->Frames=Bytes;
        Bed->Speech.emplace(Bytes,[Data](size_t I)
        {
            const int Word=int(Data[I])+256*int(Data[I+1]);
            return Word<32768 ? Word:Word-65536;
        });
    }
    if (Skip)
    {
        Pcm.erase(Pcm.begin(),Pcm.begin()+2*Skip);
        for (size_t I=0;I<std::min(Pcm.size(),size_t(384));++I)
            Pcm[I]=int16_t(int(Pcm[I])*int(I/2)/192);
    }
    return Pcm;
}
std::vector<int16_t> Load(Cue At,EncoreBed* Bed=nullptr);
}
