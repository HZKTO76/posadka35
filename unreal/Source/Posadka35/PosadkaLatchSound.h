// №44 «Чужие ключи». Стерео PCM16 LR 48 кГц. Вайпер остаётся за воротами.
// Шумы предметов и сигнал для Царёва. Реплики даны в субтитрах.
#pragma once
#include "PosadkaLatchTiming.h"
#include "PosadkaLetterSound.h"
#include "PosadkaHomeSound.h"

namespace PosadkaLatch::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMothersYard::Foley::Detail::Clunk;
using PosadkaMothersYard::Foley::Detail::Step;
using PosadkaMothersYard::Foley::Detail::Creak;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Material;

// Со двора доносятся низкий гул с улицы и шорох в двух ушах.
// Другая точка отсчёта при каждой склейке. Непрерывный шум без петель.
inline Pcm Outside(int Span,Event E)
{
    const int Count=Span*Ms;
    Pcm Out(Count*2);
    Air Road,Breeze[2];
    const int Seed=1068107*int(E);
    // Фон за воротами ограничен по частоте. Интерполяция с 12 кГц,
    // стук, звяканье ключей и все ближние источники остаются на 48 кГц.
    int Previous[2]{};
    for (int I=9*Ms;I<=Count-11*Ms;I+=4)
    {
        const double In=Soft(I-9*Ms,78*Ms),Fade=In*Soft(Count-11*Ms-I,126*Ms);
        const double Street=Road.Band(Noise(I+Seed),.012,.16);
        for (int C:{0,1})
        {
            const double Wind=Breeze[C].Band(Noise(2*I+C+Seed+312091),.11,.68);
            const int To=int(Fade*(1040.*Street+940.*Wind));
            for (int J=0;J<4;++J)
                Out[2*(I+J)+C]=int16_t(Previous[C]+(To-Previous[C])*J/4);
            Previous[C]=To;
        }
    }
    return Out;
}

// Сигнал справа, слева раннее отражение от бокса Царёва. Рука уже
// возвращается, когда игрок может нажать E второй раз через 300 мс.
inline void Signal(Pcm& Out)
{
    constexpr int At=CueMs(Event::Knock);
    std::array<float,120*Ms> Plate{};
    using PosadkaEncore::Detail::Strike;
    Strike(Plate,0,136.,.027,5140.);
    Strike(Plate,0,317.,.021,3190.);
    Strike(Plate,0,844.,.012,2140.);
    Strike(Plate,0,1448.,.007,1530.);
    for (int I=0;I<Impulses::Size;++I)
        Plate[I]+=float(5960.*Material().Sheet[I]+1930.*Impulses::At(Material().Steel,I-919));
    Fabric(Out,14,118,.42,1460.);
    Place(Out,At,120,.53,[&](int N){return Plate[N];});
    Place(Out,At+17,120,-.64,[&](int N){return .21*Plate[N];});
}

// Два ключа на разрезном кольце. Лёгкая бирка отскакивает последней.
inline void Bunch(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,279,Side,[=](int N)
    {
        const auto Ping=[&](int Lag){return Impulses::At(Material().Steel,N-Lag*Ms);};
        return Level*(9250.*Ping(0)+7670.*Ping(21)+5980.*Ping(56)+4370.*Ping(109)+
            2490.*Ping(176)+3770.*Impulses::At(Material().Latch,N-143*Ms));
    });
}

inline void Slide(Pcm& Out)
{
    constexpr int Begin=600,Stop=CueMs(Event::Tray),Count=(Stop-Begin)*Ms;
    Bunch(Out,145,.19,.46);
    Clunk(Out,Begin,.17,.67);
    // Трение растёт к середине хода. Два сварных стыка на направляющих.
    Place(Out,Begin,Stop-Begin,.31,[Dust=Air{},Spin=0.](int N) mutable
    {
        const double Speed=4.*N*(Count-N)/(double(Count)*Count);
        const double Grit=Dust.Band(Noise(5719+N),.023,.44);
        Spin+=Tau*(123.+249.*Speed+76.*Grit)/Rate;
        return Speed*(2670.*Grit+713.*std::sin(Spin)+374.*std::sin(2.44*Spin));
    });
    Bunch(Out,837,.22,.36);
    Bunch(Out,1404,.33,.45);
    Clunk(Out,Stop,.42,1.11);
    Bunch(Out,Stop+18,.45,1.15);
    Fabric(Out,2463,462,.49,1750.);
}

// В драке первым слышно скольжение подошвы, затем глухой удар в створку.
// Рама играет дольше локального стука, скоба дважды задевает металл.
inline void Scuffle(Pcm& Out)
{
    Fabric(Out,64,486,.48,4100.);
    Step(Out,304,.43,1.18);
    Step(Out,683,.21,.88);
    Place(Out,814,475,.14,[Sole=Air{}](int N) mutable
    {
        const double Slip=Soft(N,71*Ms)*Soft(475*Ms-N,323*Ms);
        return Slip*(4130.*Sole.Band(Noise(7731+N),.014,.37)+
            1340.*std::sin(N*(.143-N*.0000029)));
    });
    PosadkaFamiliar::Foley::Detail::StrikeBody(Out,1232,.1,82.,1.27,true);
    Clunk(Out,1286,.16,.94);
    Clunk(Out,1383,.18,.57,true);
    Creak(Out,1461,473,.33,.55,false);
    Fabric(Out,2165,405,-.24,3710.);
    Step(Out,2590,-.42,1.);
    Bunch(Out,3492,.25,.63);
    Step(Out,4710,.06,.56);
}

inline void Witness(Pcm& Out,bool Neighbour)
{
    if (Neighbour)
    {
        Creak(Out,112,510,-.71,.53,true);
        Step(Out,412,-.78,.46);
        Step(Out,1010,-.54,.79);
        Step(Out,1541,-.27,1.03);
        Fabric(Out,2217,571,-.18,2280.);
    }
    else
    {
        // В телефоне Утюга ровно та запись из №34, вплоть до нажатия
        // на диктофоне. За пределами записи снова слышен двор.
        const auto Tape=PosadkaHome::Foley::Detail::Recorder();
        constexpr int Offset=320*Ms,Span=2500*Ms;
        for (int I=0;I<Span;++I)
        {
            const double Wet=Soft(I,32*Ms)*Soft(Span-I,146*Ms);
            for (int Ch:{0,1})
            {
                auto& S=Out[2*(I+Offset)+Ch];
                S=Add(0,(1.-Wet)*S+Wet*Tape[2*I+Ch]);
            }
        }
    }
    Bunch(Out,3270,.56,.71);
    Clunk(Out,4157,.39,.54);
    Step(Out,5121,.48,.56);
}
}

inline std::vector<int16_t> Sound(Event E,bool Neighbour=false)
{
    using namespace Detail;
    constexpr int Length[]={6000,3000,2000,6000,6000,6000,4000,4000};
    static_assert(std::size(Length)==int(Event::Exit)+1);
    if (E<Event::Arrival || E>Event::Exit) return {};
    if (E==Event::Knock)
    {
        Pcm Out(Length[int(E)]*2*Ms);
        Signal(Out);
        return Out;
    }
    auto Out=Outside(Length[int(E)],E);
    switch (E)
    {
    case Event::Arrival:
        Step(Out,183,-.52,.84);
        Step(Out,651,-.31,1.05);
        Creak(Out,1164,840,.53,.81,false);
        Clunk(Out,1931,.54,1.02);
        Bunch(Out,2184,.58,.71);
        Fabric(Out,3180,574,-.27,2180.);
        Step(Out,4866,.31,.67);
        break;
    case Event::Knock:break;
    case Event::Miss:
        Fabric(Out,62,471,.46,2430.);
        Step(Out,873,-.53,1.18);
        break;
    case Event::Neighbours:
        Creak(Out,77,562,-.69,.66,true);
        Step(Out,486,-.73,.53);
        Step(Out,760,.64,.63);
        Step(Out,1017,-.59,.77);
        Step(Out,1239,.51,.80);
        Step(Out,1507,-.45,1.03);
        Step(Out,1760,.31,.94);
        Clunk(Out,2162,-.71,.74);
        Fabric(Out,2810,463,-.37,3180.);
        Bunch(Out,4014,.59,.73);
        break;
    case Event::Fight:Scuffle(Out);break;
    case Event::Proof:Witness(Out,Neighbour);break;
    case Event::Tray:Slide(Out);break;
    case Event::Exit:
        Bunch(Out,115,.35,.58);
        Step(Out,676,.15,.97);
        Step(Out,1193,-.05,.89);
        Step(Out,1663,-.29,.62);
        Step(Out,2152,-.52,.47);
        Clunk(Out,3028,.66,.57,true);
        break;
    }
    return Out;
}
}
