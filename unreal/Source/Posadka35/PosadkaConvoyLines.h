// Речь №47. Моно PCM16 LE 24 кГц поверх стерео 48 кГц.
// Метки времени общие для субтитров, сборки дублей и игрового звука.
#pragma once
#include "PosadkaSoundcheckSound.h"
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string_view>

namespace PosadkaConvoy::Dialogue
{
using PosadkaSoundcheck::Foley::Event;
struct Line
{
    Event When;
    const char* Key;
    const char* Actor;
    const char* Text;
    int StartMs,LimitMs;
    int Left,Right;
};
inline constexpr Line Lines[]={
    {Event::Start,"start","Dyusha","Он как раз выезжает. Держись сзади, не свети фарами в спину.",230,3700,58,66},
    {Event::Swap,"swap","Tsarev","Едем ровно. Улыбаемся.",1350,2550,70,68},
    {Event::Breakdown,"breakdown","Tsarev","Стоим. Хорошо стоим.",1650,2250,70,68},
    {Event::Rescue,"rescue","Utug","Так. Никому ни слова. Иди сюда.",480,3400,63,72},
    {Event::Solo,"solo","Tsarev","Греем резину, греем район.",1550,2350,70,68},
    {Event::Crew,"crew","Tsarev","Вот это я понимаю.",2190,1750,70,68},
    {Event::Finish,"finish","Tsarev","Готов.",970,940,70,68}
};
inline const Line* Find(Event When)
{
    for (const auto& L:Lines) if (L.When==When) return &L;
    return nullptr;
}

// Заказанные дубли только дополняют прежние реплики. Первая пара
// различает, кому отдали руль. Радио укладывается в паузу перед ответом.
inline constexpr Line Session[]={
    {Event::Swap,"m47_ts_wheel","Tsarev","Дай ключ. Теперь я.",1350,2550,70,68},
    {Event::Swap,"m47_ut_wheel","Tsarev","Утюг, рули. Я допишу.",1350,2550,70,68},
    {Event::Breakdown,"m47_contact","Tsarev","Это ж Дюшин звукач.",1650,2250,70,68},
    {Event::Rescue,"m47_pickup","Utug","Садись, брат. Микрофон я заберу.",480,3400,63,72},
    {Event::Solo,"m47_crowd","Tsarev","Утюг, поднимешь зал?",1550,2350,70,68},
    {Event::Crew,"m47_winch","Tsarev","Плавно, брат.",2190,1750,70,68},
    {Event::Breakdown,"m47_stall","Engineer","Заглох. Антон снимет.",70,1490,58,66},
    {Event::Solo,"m47_mic","Utug","А второй микрофон?",90,1390,62,70},
    {Event::Crew,"m47_strap","Bpanchik","Звукача забрал. Тяните!",70,2020,58,66},
    {Event::Finish,"m47_check","Anton","Готов?",70,830,58,66}
};
inline const Line* Reply(Event When,int Driver,bool Known)
{
    switch (When)
    {
    case Event::Swap:return Driver==1 ? &Session[0]:&Session[1];
    case Event::Breakdown:return Known ? &Session[2]:nullptr;
    case Event::Rescue:return &Session[3];
    case Event::Solo:return &Session[4];
    case Event::Crew:return &Session[5];
    default:return nullptr;
    }
}
inline const Line* Intro(Event When)
{
    for (const auto& L:Session) if (L.When==When && L.StartMs<100) return &L;
    return nullptr;
}

// Титр появляется с первым отсчётом очереди голоса. Если дубль
// недоступен, сохраняем тот же вход и показываем архивную реплику.
inline const Line* Caption(Event When,int Driver,bool Known,bool Recorded,double Time)
{
    const auto* Alt=Recorded ? Reply(When,Driver,Known):nullptr;
    const auto* Answer=Alt ? Alt:Find(When);
    const auto* Radio=Intro(When);
    const double Ms=(Time+1.e-6)*1000.;
    if (Answer && Ms>=Answer->StartMs) return Answer;
    if (Radio && Ms>=Radio->StartMs) return Radio;
    return nullptr;
}

// При испорченном файле не приглушаем фон. Проверяем те же границы,
// что в VoiceDelivery.py, до записи первого отсчёта в стереобуфер.
inline bool ValidPcm(const uint8_t* Data,size_t Bytes,int MaxMs)
{
    if (!Data || MaxMs<100 || Bytes%2 || Bytes<48*100 || Bytes>48*size_t(MaxMs)) return false;
    const std::string_view Tag(reinterpret_cast<const char*>(Data),4);
    if (Tag=="RIFF" || Tag=="OggS" || Tag=="fLaC" || Tag.substr(0,3)=="ID3") return false;
    int64_t Energy=0;
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const int Value=Bits<32768 ? Bits:Bits-65536;
        if (std::abs(Value)>=32767) return false;
        Energy+=int64_t(Value)*Value;
    }
    return Energy>=180*180*int64_t(Bytes/2);
}

// Один входной отсчёт занимает два байта и два выходных кадра.
// Управляем только фоном, одним коэффициентом для обоих каналов.
// Паузы между слогами удерживаем, в долгих паузах возвращаем фон.
struct SpeechEnvelope
{
    static constexpr int Block=480,Depth=3600; // 10 мс, остаток фона 25% (−12 дБ)
    std::vector<int> Gain;
    size_t Lead=0;

    template<class Read>
    SpeechEnvelope(size_t Bytes,Read Sample):Gain((Bytes+Block-1)/Block+1)
    {
        // Защищаем длинное вступление из точных нулей (оба стука в №60).
        // Оставляем все исходные отсчёты на своих местах, включая тишину.
        while (Lead<Bytes && !Sample(Lead)) Lead+=2;
        if (Lead<12*Block) Lead=0;

        int Hold=0;
        for (size_t K=0;K+1<Gain.size();++K)
        {
            const size_t End=std::min(Bytes,(K+1)*Block);
            int64_t Power=0;
            for (size_t I=K*Block;I<End;I+=2)
            {
                const int X=Sample(I);
                Power+=int64_t(X)*X;
            }
            if (Power>=int64_t(120*120)*int64_t((End-K*Block)/2)) Hold=13;
            if (Hold>0) {Gain[K]=Depth;--Hold;}
            else if (K) Gain[K]=std::max(0,Gain[K-1]-Block/2);
        }
        // Сначала смотрим вперёд по уже загруженному дублю. Подъём
        // подавления за 75 мс, восстановление за 150 мс после удержания.
        for (size_t K=Gain.size()-1;K>0;--K)
            Gain[K-1]=std::max(Gain[K-1],Gain[K]-Block);
    }

    int Duck(size_t Frame,size_t Bytes) const
    {
        const size_t K=Frame/Block;
        const int A=Gain[K],B=Gain[K+1];
        const int Level=A+(B-A)*int(Frame%Block)/Block;
        return std::min({Level,int(Frame-Lead),int(Bytes-1-Frame)});
    }
};

inline bool Mix(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    if (L.StartMs<0 || L.LimitMs<100 || !Data || Bytes%2 || Bytes<48*100 || Bytes>48*size_t(L.LimitMs)) return false;
    const size_t Begin=48*size_t(L.StartMs);
    // Два выходных кадра на отсчёт. Не выпускаем голос за границу сцены.
    if (Begin+Bytes>Bed.size()/2) return false;
    const auto Sample=[&](size_t I){
        const int Word=int(Data[I])+256*int(Data[I+1]);
        return Word<32768 ? Word:Word-65536;
    };
    const SpeechEnvelope Volume(Bytes,Sample);
    for (size_t I=Volume.Lead;I<Bytes;I+=2)
    {
        const int A=Sample(I),B=I+2<Bytes ? Sample(I+2):0;
        for (size_t J=0;J<2;++J)
        {
            const size_t Frame=I+J;
            const int Level=int(std::min({Frame,Bytes-1-Frame,size_t(192)}));
            const int Speech=(J ? (A+B)/2:A)*Level/192;
            const int Duck=Volume.Duck(Frame,Bytes);
            for (size_t Channel=0;Channel<2;++Channel)
            {
                auto& Out=Bed[(Begin+Frame)*2+Channel];
                const int V=int(Out)*(4800-Duck)/4800+Speech*(Channel ? L.Right:L.Left)/100;
                Out=int16_t(std::clamp(V,-32768,32767));
            }
        }
    }
    return true;
}
// Отказ до сведения сохраняет фон и разрешает Render взять прежнюю запись.
inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    return ValidPcm(Data,Bytes,L.LimitMs) && Mix(Bed,L,Data,Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(Event When,int Driver,bool Known,bool& Used,Loader Load)
{
    auto Track=PosadkaSoundcheck::Foley::Sound(When);
    const auto* Alt=Reply(When,Driver,Known);
    Used=Alt && Load(Track,*Alt);
    if (!Used)
        if (const auto* L=Find(When)) Load(Track,*L);
    if (const auto* L=Intro(When)) Load(Track,*L);
    return Track;
}
std::vector<int16_t> Play(Event When,int Driver,bool Known,bool& Used);
}
