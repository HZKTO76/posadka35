// №49 «Без копии». Ночной бокс Антона, стерео PCM16 48 кГц.
// Отдельная дорожка предметных шумов. Речь с телефона добавляет Dialogue.
#pragma once
#include "PosadkaContractRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaContract::Foley
{
inline constexpr int ApproachMs=2000,ImpactMs=2500;
inline constexpr int FirstPenMs=4500,SecondPenMs=6500;
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMothersYard::Foley::Detail::Clunk;
using PosadkaMothersYard::Foley::Detail::Creak;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaOpenAir::Foley::Detail::MixPcm;

inline Pcm Box(Phase P,int Span)
{
    Pcm Out(2*Span*Ms);
    // 50 Гц от трансформатора и вторая гармоника. Справа вытяжка,
    // слева дорога за воротами. Обе полосы лежат ниже 4 кГц.
    constexpr int Period=Rate/50;
    static const auto Mains=[](){
        std::array<double,Period+5> Cycle{};
        for (int I=0;I<int(Cycle.size());++I)
        {
            const double Angle=(I%Period)*Tau/Period;
            Cycle[I]=127.*std::sin(Angle)+81.*std::sin(Angle*2.+.6);
        }
        return Cycle;
    }();
    const int Key=19087*int(P);
    Air Fan,Road,Gust;
    double LastL=0.,LastR=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=6)
    {
        const double Move=Gust.Band(Noise(Key-N),.00012,.0011);
        const double Traffic=(805.+32300.*std::abs(Move))*Road.Band(Noise(Key+N),.013,.18);
        const double Motor=845.*Fan.Band(Noise(Key+871-N),.034,.47);
        const double Fade=Soft(N-8*Ms,87*Ms)*Soft((Span-8)*Ms-N,119*Ms);
        const double Left=Fade*(Traffic+.26*Motor),Right=Fade*(.39*Traffic+Motor);
        const int Slot=(N+Key)%Period;
        for (int I=0;I<6;++I)
        {
            const double Hum=Fade*Mains[Slot+I];
            const int J=(N+I)*2;
            Out[J]=MixPcm(0,LastL+(Left-LastL)*I/6.+.7*Hum);
            Out[J+1]=MixPcm(0,LastR+(Right-LastR)*I/6.+Hum);
        }
        LastL=Left;LastR=Right;
    }
    return Out;
}

inline void Tin(Pcm& Out,int At)
{
    Clunk(Out,At,-.75,.51,true);
    Creak(Out,At+62,721,-.59,.63,false);
    Shoes(Out,At+356,-.43,.71);
    Shoes(Out,At+823,-.28,.63);
    // За защёлкой запаздывает незакреплённый лист обшивки.
    Clunk(Out,At+1112,-.68,.78);
    static const auto Panel=[](){
        std::array<float,309*Ms> Wave{};
        Strike(Wave,0,91.,.076,3410.);
        Strike(Wave,0,236.,.048,2910.);
        Strike(Wave,0,397.,.053,1270.);
        return Wave;
    }();
    for (int Lag:{0,58,113})
        PosadkaCafe::WindowSound::Place(Out,At+1134+Lag,309,-.73,[Lag](int N){return Panel[N]/(1.+Lag*.038);});
}

// Повтор выбора и загрузка заново используют готовые контакты двери,
// сохраняя разный ход петель при входе Утюга и появлении Царёва.
template<int At>
inline void Door(Pcm& Out)
{
    static const auto Contact=[](){
        constexpr int Span=1134+113+309+1; // Панель, последнее отражение и задержка дальнего уха.
        Pcm Full((At+Span)*96);
        Tin(Full,At);
        return Pcm(Full.begin()+At*96,Full.end());
    }();
    for (size_t I=0;I<Contact.size();++I)
    {
        auto& Sample=Out[At*96+I];
        Sample=int16_t(std::clamp(int(Sample)+Contact[I],-32768,32767));
    }
}

inline void Drawer(Pcm& Out,int At)
{
    Tap(Out,At,.74,.53,506.,true);
    PosadkaCafe::WindowSound::Place(Out,At+46,607,.64,[Roll=Air{},Rattle=Air{}](int N) mutable
    {
        const double Speed=Soft(N,122*Ms)*Soft(607*Ms-N,203*Ms);
        const double Track=Roll.Band(Noise(N+67),.013,.106);
        const double Grain=Rattle.Band(Noise(N+533),.11,.43);
        return Speed*(6580.*Track+2250.*Grain);
    });
    Clunk(Out,At+638,.57,.67);
    for (int I:{0,157,372}) Letter(Out,At+804+I,302,.43-I*.0004,.48);
}

// Прозрачная крышка отщёлкивается, лапки в центре отпускают диск.
// В конце слышен шорох конверта по столу.
inline void Disc(Pcm& Out)
{
    static const auto Snap=[](){
        std::array<float,79*Ms> Wave{};
        Strike(Wave,0,1827.,.007,4190.);
        Strike(Wave,0,3169.,.012,2950.);
        Strike(Wave,0,589.,.018,3180.);
        return Wave;
    }();
    Tap(Out,157,.47,.58,213.);
    for (int At:{788,807,1661,1753,1760})
        PosadkaCafe::WindowSound::Place(Out,At,79,At<1000 ? .51:.19,[At](int N){return (At==788 || At==1753 ? .87:.54)*Snap[N];});
    Rustle(Out,912,581,.38,.41);
    Tap(Out,2188,-.24,.36,638.);
    Letter(Out,2802,778,-.41,.88);
    Tap(Out,3601,-.37,.39,142.);
}

inline void Press(Pcm& Out,int At,double Gain)
{
    // Первым приходит глухой удар клише о стол. Возвратная пружина
    // дребезжит в корпусе, бумага поднимается за краем штампа.
    static const auto Base=[](){
        std::array<float,231*Ms> Wave{};
        Strike(Wave,0,114.,.044,6450.);
        Strike(Wave,0,249.,.027,3870.);
        Strike(Wave,0,1431.,.009,2320.);
        Strike(Wave,26*Ms,833.,.041,2050.);
        return Wave;
    }();
    PosadkaCafe::WindowSound::Place(Out,At,231,.16,[=,Dust=Air{}](int N) mutable
    {
        return Gain*(Base[N]+5270.*Dust.Band(Noise(At+N),.073,.49)*Soft(14*Ms-N,14*Ms));
    });
    Letter(Out,At+245,236,.08,.49);
    Tap(Out,At+388,.22,.31,829.,true);
}

inline void Stroke(Pcm& Out,int At,bool Partner)
{
    const double Side=Partner ? -.34:.32;
    // Одна длинная петля и два отрыва пера, подписи разного размаха.
    Tap(Out,At,Side,.34,412.);
    for (int I=0;I<3;++I)
    {
        const int Begin=At+(I==0 ? 9:I==1 ? (Partner ? 344:247):(Partner ? 481:407));
        const int Span=I==0 ? (Partner ? 281:189):I==1 ? 95:(Partner ? 167:247);
        PosadkaCafe::WindowSound::Place(Out,Begin,Span,Side+.047*I,[=,Grain=Air{},Board=Air{}](int N) mutable
        {
            const double Load=Soft(N,9*Ms)*Soft(Span*Ms-N,29*Ms);
            const double Glide=Grain.Band(Noise(13*Begin+N),.16,.81);
            const double Bend=Board.Band(Noise(411*Begin+N),.021,.156);
            const double Pressure=1.+.34*std::sin(Tau*(Partner ? 11.3:16.7)*N/Rate);
            return Load*Pressure*(3710.*Glide+3180.*Bend);
        });
    }
    Tap(Out,At+737,Side+.09,.28,369.);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    switch (V.Now)
    {
    case Phase::Entry:
    {
        auto Out=Box(V.Now,6000);
        Door<76>(Out);
        Drawer(Out,2245);
        Letter(Out,4280,816,.21,.79);
        Tap(Out,5241,.13,.53,163.);
        return Out;
    }
    case Phase::Read:
    {
        auto Out=Box(V.Now,4000);
        Letter(Out,69,854,-.23,.86);
        Rustle(Out,1110,679,-.42,.57);
        Tap(Out,2290,.38,.46,218.);
        Tap(Out,2524,.42,.41,197.);
        Letter(Out,3041,706,-.07,.69);
        return Out;
    }
    case Phase::Case:
    {
        auto Out=Box(V.Now,4000);
        Disc(Out);
        return Out;
    }
    case Phase::Tape:
    {
        auto Out=Box(V.Now,4000);
        Tap(Out,37,.31,.32,833.);
        // Хлопки первого ряда попали на телефон вместе с голосом Царёва.
        for (int At:{96,182,248,377,613,726,1044})
            PosadkaOpenAir::Foley::Detail::Clap(Out,At,.36,1680.,At*71,false);
        Tap(Out,2018,.33,.36,547.);
        Rustle(Out,2861,601,.52,.69);
        Tap(Out,3503,.41,.49,166.);
        return Out;
    }
    case Phase::Stamp:
    {
        auto Out=Box(V.Now,4000);
        Letter(Out,112,562,.11,.62);
        Tap(Out,1008,.52,.51,426.);
        Clunk(Out,ApproachMs,.41,.49,true);
        Rustle(Out,ApproachMs+63,337,.27,.83);
        Press(Out,ImpactMs,.92);
        Tap(Out,3402,.63,.48,189.);
        return Out;
    }
    case Phase::Miss:
    {
        auto Out=Box(V.Now,2000);
        Letter(Out,114,587,-.36,.82);
        Tap(Out,803,-.23,.46,132.);
        Rustle(Out,1285,527,.46,.74);
        return Out;
    }
    case Phase::Seal:
    {
        auto Out=Box(V.Now,4000);
        Letter(Out,118,448,-.07,.82);
        // Удар уже прозвучал в Stamp. Корпус возвращается на подушку.
        Rustle(Out,745,311,.44,.54);
        Tap(Out,976,.46,.24,184.);
        Rustle(Out,1897,746,.21,.76);
        Tap(Out,2980,.48,.53,268.);
        Letter(Out,3123,593,-.21,.79);
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Box(V.Now,10000);
        if (V.Stamped) Letter(Out,314,607,.17,.67);
        Tap(Out,1174,.33,.49,562.);
        if (V.Pick!=2) Door<2000>(Out);
        else Rustle(Out,2553,718,.36,.64);
        Letter(Out,3697,527,-.12,.76);
        Stroke(Out,FirstPenMs,false);
        if (V.Pick!=2)
        {
            Rustle(Out,5470,672,-.14,.69);
            Stroke(Out,SecondPenMs,true);
        }
        else Letter(Out,6241,718,.32,.68);
        Tap(Out,7527,.08,.51,214.);
        Rustle(Out,8408,747,.38,.61);
        Tap(Out,9411,.39,.35,372.);
        return Out;
    }
    case Phase::Review:
    {
        auto Out=Box(V.Now,2000);
        Letter(Out,149,671,V.Pick==2 ? .44:-.21,.73);
        Tap(Out,1137,.36,.41,259.);
        return Out;
    }
    default:return {};
    }
}
}
