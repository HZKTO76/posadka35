// №68 «Левый канал». Студия из №51, эфир сходки из №67. Стерео PCM16 48 кГц.
#pragma once
#include "PosadkaLeftRun.h"
#include "PosadkaStudioSound.h"
#include "PosadkaSuiteSound.h"
#include "PosadkaMaster.h"

namespace PosadkaLeft::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),PunchMs=int(Take::Punch*1000.+.5);
inline constexpr int FirstKnock=400,SecondKnock=1200;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Choose && V.Preview) return 1800;
    return V.Now==Phase::Beat ? BeatMs:V.Parts()*BeatMs;
}
inline bool Music(const Take& V)
{
    return (V.Now==Phase::Verse || V.Now==Phase::Beat) && (V.Pick==1 || V.Pick==3);
}

namespace Detail
{
namespace Airwaves=PosadkaOpenAir::Foley::Detail;
using namespace PosadkaCafe::WindowSound;
using Airwaves::MixPcm;
using Airwaves::Tap;
using Airwaves::Rustle;

// Две крайние точки хода совпадают с движением левой руки.
// Контакт щёлкает на выходе из паза, трение зависит от скорости движка.
inline void Slide(Pcm& Out,int Start,int Length)
{
    PosadkaCafe::WindowSound::Place(Out,Start,Length,-.61,[=,Dust=Air{},Motor=Air{}](int I) mutable
    {
        const double T=double(I)/(Length*Ms),V=4.*T*(1.-T);
        const double Slip=Dust.Band(Noise(I+Start*29),.14,.63);
        const double Rail=Motor.Band(Noise(Start*13-I),.0008,.022);
        return V*(2140.*Slip+4590.*Rail);
    });
    Tap(Out,Start+Length,-.61,.31,353.);
}

// Микрофон сходки остаётся в левом мониторе. На разных входах слышны
// толпа возле Бпанчика, отмашка судьи или воздух у машины.
inline void StreamBed(Pcm& Out,Voice Who)
{
    static const auto Crowd=Airwaves::Rows(PosadkaOpenAir::Phase::Offer,BeatMs);
    for (int I=0;I<BeatMs*Ms;++I)
    {
        const double Front=.38*Crowd[2*I]+.25*Crowd[2*I+1];
        Out[2*I]=MixPcm(Out[2*I],Front);
        Out[2*I+1]=MixPcm(Out[2*I+1],.28*Front);
    }
    if (Who==Voice::Engineer) Tap(Out,138,-.84,.43,845.,true);
    if (Who==Voice::Bpanchik) Rustle(Out,997,622,-.88,.49);
    if (Who==Voice::Utug)
    {
        PosadkaCafe::WindowSound::Place(Out,151,692,-.83,[Valve=Air{}](int N) mutable
        {
            const double Flow=Soft(N,17*Ms)*Soft(692*Ms-N,620*Ms);
            return 3300.*Flow*Valve.Band(Noise(741+N),.082,.7);
        });
    }
}

// Только проверенный мастер r02. На отметке 9,54 с из «На спор»
// замыкается клавиша эфира. В паузе выносим знакомый знак поверх музыки.
inline void Record(Pcm& Out,const Take& V,const PosadkaSound::Master* Source)
{
    if (!Source || !Source->Ready()) return;
    const bool Cue=V.Now==Phase::Beat;
    const double In=9.54-PunchMs*.001-(Cue ? 0.:3.*Seconds);
    const int Count=int(Out.size()/2);
    Pcm Tape(Out.size());
    Source->OnTheBet(Tape.data(),Count,In);
    for (int I=0;I<Count;++I)
    {
        double Level=.79*Soft(I-3*Ms,23*Ms)*Soft(Count-I-4*Ms,43*Ms);
        if (!Cue && V.Pick==3) Level*=1.-.72*Soft(I-2*BeatMs*Ms,180*Ms);
        if (Cue) Level*=1.-.58*Soft(I-(PunchMs-82)*Ms,78*Ms)*Soft((PunchMs+280)*Ms-I,201*Ms);
        for (int C:{0,1}) Out[2*I+C]=MixPcm(Out[2*I+C],Level*Tape[2*I+C]);
    }
}

// Ровно те же шумы, которые мог записать игрок. Слева звон №12
// либо два удара по створке из показа №67 с тем же интервалом 800 мс.
inline void Send(Pcm& Out,bool Bell,int Offset=2*BeatMs)
{
    if (Bell)
    {
        static const PosadkaEncore::Detail::Sounds Bank;
        PosadkaCafe::WindowSound::Place(Out,Offset+FirstKnock,410,-.92,[](int I){return Bank.Bell[I];});
    }
    else for (int Delay:{FirstKnock,SecondKnock})
    {
        Tap(Out,Offset+Delay,-.92,.76,127.,true);
        Tap(Out,Offset+Delay+38,.37,.18,197.,true);
    }
}

// Ответ из салона. Низкий отклик панели, короткий контакт костяшки
// и дребезг потолочного плафона у микрофона. Слабее на повторном ударе.
inline void RoofHit(Pcm& Out,int At,double Gain)
{
    static const auto SheetMode=[]{
        std::array<float,327*Ms> M{};
        using PosadkaEncore::Detail::Strike;
        Strike(M,0,92.,.097,5130.);
        Strike(M,0,210.,.063,3700.);
        Strike(M,11,374.,.048,2480.);
        Strike(M,34,828.,.011,1720.);
        Strike(M,11*Ms,2187.,.016,1310.);
        return M;
    }();
    PosadkaCafe::WindowSound::Place(Out,At,327,-.68,[=,Ceiling=Air{}](int I) mutable
    {
        const double Hit=Soft(7*Ms-I,7*Ms)*Noise(At+I)*2875.;
        return Gain*Ceiling.Band(Hit+SheetMode[I],.006,.59);
    });
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Source=nullptr)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=PosadkaStudio::Foley::Detail::Booth(PosadkaStudio::Phase::Listen,Span);
    if (Music(V)) Record(Out,V,Source);
    switch (V.Now)
    {
    case Phase::Choose:
        Send(Out,V.Bell,0);
        break;
    case Phase::Entry:
        Rustle(Out,97,537,.35,.47);
        Tap(Out,BeatMs-108,-.56,.53,257.);
        Tap(Out,BeatMs+471,-.24,.33,327.);
        break;
    case Phase::Listen:
        StreamBed(Out,V.Say(0).Actor);
        Slide(Out,560,690);
        Slide(Out,2890,760);
        break;
    case Phase::Verse:
        if (V.Pick==2)
        {
            Tap(Out,139,-.38,.37,147.);
            PosadkaSuite::Foley::Detail::Message(Out,3*BeatMs-685,.65);
        }
        else
        {
            Slide(Out,560,490);
            Slide(Out,1260,500);
            if (V.Pick==3 && (V.Bell || V.Gate)) Send(Out,V.Bell);
        }
        break;
    case Phase::Beat:
        Tap(Out,PunchMs,-.22,.56,421.);
        break;
    case Phase::Reply:
        if (V.Pick==2)
        {
            Tap(Out,57,.65,.47,486.);
            Rustle(Out,195,400,.51,.53);
        }
        else
        {
            // Щелчок передачи в начале ответа слышен и при раннем попадании.
            Tap(Out,9,-.57,.93,684.);
            Tap(Out,58,-.54,.48,193.);
            RoofHit(Out,FirstKnock,1.18);
            RoofHit(Out,SecondKnock,.96);
            Rustle(Out,2*BeatMs+190,410,-.24,.5);
        }
        break;
    default:break;
    }
    return Out;
}
}
