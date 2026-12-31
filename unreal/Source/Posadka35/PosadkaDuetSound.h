// №41 «Без авторских». ДК в Харовске, стерео PCM16 LR 48 кГц.
// Единственный музыкальный источник — проектный мастер r02. При его
// отсутствии остаётся слышен весь спектакль с предметами и записями.
#pragma once
#include "PosadkaDuetTiming.h"
#include "PosadkaProofSound.h"
#include "PosadkaMaster.h"

namespace PosadkaDuet::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaProof::Foley::Detail::Microphone;
using PosadkaProof::Foley::Detail::Hinge;
using PosadkaProof::Foley::Detail::Tap;
using PosadkaProof::Foley::Detail::Rustle;

// Дальние ряды, шум вытяжки над сценой. Из фойе зал не слышен.
inline Pcm Room(int Length,bool Public)
{
    Pcm Out(2*Ms*Length);
    if (!Public) PosadkaAppraisal::Foley::Detail::Interior(Out,11,Length-40);
    else
    {
        for (int Sign:{-1,1})
        {
            Place(Out,17,Length-53,.88*Sign,[=,Fan=Air{},Rows=Air{},Drift=Air{}](int N) mutable
            {
                const double V=Noise(N+26817*Sign+Length);
                const double Wind=Fan.Band(V,.003,.053);
                const double Sway=Drift.Band(V,.00007,.00041);
                const double Crowd=Rows.Band(Noise(N+Sign*1121),.018,.173);
                return Soft(N,154*Ms)*Soft((Length-53)*Ms-N,252*Ms)*
                    (2140.*Wind+(950.+53300.*std::abs(Sway))*Crowd);
            });
            Rustle(Out,412+Sign*170,570,.77*Sign,.38);
            Rustle(Out,Length-781+Sign*161,491,.91*Sign,.45);
        }
    }
    return Out;
}

// Редкие хлопки в ближних рядах, за ними более глухие у стены.
inline void Hands(Pcm& Out,int At)
{
    for (int I=0;I<31;++I)
    {
        const double Pan=Noise(I+6117);
        const int Delay=I*39+int(30.*std::abs(Noise(I+517)));
        Place(Out,At+Delay,149,Pan,[=,Palm=Air{}](int N) mutable
        {
            const auto Smack=Palm.Band(Noise(N+I*179),.085,.76);
            return (7470.-I*139.)*Smack*(std::exp(-N/462.)+.17*std::exp(-N/1756.));
        });
    }
}

inline Pcm Prepare(Event Cue)
{
    const bool OnStage=Cue==Event::Stage || Cue==Event::Start || Cue==Event::Miss;
    Pcm Out=Room(Cue==Event::Start ? 4800:Cue==Event::Miss ? 2400:3200,OnStage);
    if (Cue==Event::Arrival)
    {
        Tap(Out,104,-.65,.78,234.,true);
        Hinge(Out,219,-.59);
        Shoes(Out,513,-.53,.73);
        Shoes(Out,983,-.32,.88);
        Shoes(Out,1507,-.15,1.);
        Tap(Out,1872,-.83,1.23,82.);
        Tap(Out,1963,-.78,.61,226.,true);
        Rustle(Out,2137,763,.58,.91);
    }
    else if (Cue==Event::Foyer)
    {
        Rustle(Out,73,791,.41,1.);
        Tap(Out,671,.35,.84,154.);
        Rustle(Out,1203,583,-.53,1.14);
        Tap(Out,1759,-.48,.62,508.,true);
        Shoes(Out,2483,.56,.76);
    }
    else if (Cue==Event::Stage)
    {
        Tap(Out,143,-.44,.89,371.,true);
        Tap(Out,221,-.32,.57,173.);
        Microphone(Out,341,-.27);
        Shoes(Out,1229,.42,.83);
        Microphone(Out,2035,.3);
        Tap(Out,2677,.23,.46,131.);
    }
    else if (Cue==Event::Start)
    {
        // Одна и та же улика из №40. Сухой скрип, 40 мс тишины перед
        // сигналом, затем точный удар жестяного крыла у начала окна.
        // В промежутках слышны щелчки кнопки и отклик сцены.
        for (int I=0;I<3;++I)
        {
            const int At=CueMs(I);
            Tap(Out,At-781,.37,.48,147.);
            Tap(Out,At+372,-.62,.26,108.);
            PosadkaProof::Foley::Detail::Replay(Out,At);
        }
        Tap(Out,4301,.08,.71,176.);
    }
    else
    {
        Tap(Out,43,-.19,1.18,116.);
        Tap(Out,82,-.18,.71,387.,true);
        Microphone(Out,117,.13);
        Rustle(Out,916,783,.57,1.);
        Tap(Out,2014,.37,.58,147.);
    }
    return Out;
}

inline void Track(Pcm& Out,const PosadkaSound::Master* Music,bool Read)
{
    if (!Music || !Music->Ready()) return;
    // Снимаем восемь секунд из конца окна. Пишем небольшими пакетами
    // поверх эффектов. На чтении сохраняем ту же фазу, убираем 12 дБ.
    constexpr int Block=480;
    int16_t Fragment[2*Block];
    for (int I=0;I<800;++I)
    {
        std::fill_n(Fragment,2*Block,int16_t(0));
        Music->OnTheBet(Fragment,Block,8.+I*.01);
        for (int J=0;J<Block;++J)
        {
            const int Frame=I*Block+J;
            const double Fade=Soft(Frame-24*Ms,153*Ms)*Soft(7971*Ms-Frame,106*Ms);
            const double Gain=(Read ? .205:.82)*Fade;
            for (int Ch:{0,1})
            {
                auto& Sample=Out[2*Frame+Ch];
                Sample=Add(Sample,Gain*Fragment[2*J+Ch]);
            }
        }
    }
}

inline Pcm Performance(Event Cue,const PosadkaSound::Master* Music)
{
    if (Cue==Event::Deal)
    {
        Pcm Out=Room(6400,false);
        Shoes(Out,71,.71,.52);
        Shoes(Out,612,.35,.92);
        Tap(Out,1239,.14,.99,112.);
        Rustle(Out,1593,891,.37,1.2);
        Rustle(Out,2582,627,-.46,1.);
        Tap(Out,3532,-.51,.74,158.);
        Rustle(Out,3877,1109,-.62,1.);
        Tap(Out,5091,.55,.81,327.,true);
        Shoes(Out,5787,-.15,.69);
        return Out;
    }
    Pcm Out=Room(8000,true);
    switch (Cue)
    {
    case Event::Remix:
        // Царёв выводит на колонки звуки вещей и дверь из трёх заявлений.
        PosadkaProof::Foley::Detail::Rim(Out,105,-.67);
        Microphone(Out,608,.32);
        for (int At:{1241,1741}) PosadkaProof::Foley::Detail::Escapement(Out,At,.6);
        PosadkaProof::Foley::Detail::Replay(Out,3586);
        for (int At:{4473,4973,5473}) PosadkaProof::Foley::Detail::Escapement(Out,At,.6);
        Hands(Out,6359);
        Track(Out,Music,false);
        break;
    case Event::Read:
        // Два микрофона, два конца стола. На передаче слова меняется план.
        for (int I=0;I<3;++I)
        {
            const int At=2000*I;
            const double Pan=I==1 ? .48:-.48;
            Rustle(Out,At+57,589,Pan,1.04);
            Microphone(Out,At+601,Pan);
            Rustle(Out,At+1221,473,Pan,.77);
            Tap(Out,At+1713,Pan,.47,113.);
        }
        // Вместо голосов свидетелей даём залу услышать ту же дверь, что в №40.
        PosadkaProof::Foley::Detail::Replay(Out,3586);
        Hands(Out,6601);
        Track(Out,Music,true);
        break;
    case Event::Refund:
        Microphone(Out,231,-.36);
        for (int At:{1152,1413,1606}) Tap(Out,At,.57,.51,374.);
        Tap(Out,1995,.53,1.03,487.,true);
        Tap(Out,2051,.52,.89,94.);
        for (int J=0;J<32;++J) Tap(Out,2657+J*32,.54,.19,172.);
        Rustle(Out,2774,943,.44,.93);
        Rustle(Out,3852,273,.38,1.46);
        Microphone(Out,4469,-.31);
        Tap(Out,5782,.52,1.16,104.);
        Hands(Out,6326);
        break;
    case Event::Receipts:
        Tap(Out,52,-.18,1.16,86.);
        for (int I=0;I<3;++I)
        {
            const int At=453+2180*I;
            const double Pan=.47*I-.45;
            Rustle(Out,At,734,Pan,1.22);
            Tap(Out,At+607,Pan,.68,167.);
            Rustle(Out,At+1168,381,-Pan,.83);
            Tap(Out,At+1751,-Pan,.94,231.);
        }
        // В варианте со звоном Утюг обращает внимание зала на дверь.
        PosadkaProof::Foley::Detail::Replay(Out,1493);
        PosadkaProof::Foley::Detail::Replay(Out,4712);
        Microphone(Out,7132,-.21);
        break;
    default:break;
    }
    return Out;
}

inline Pcm Exit(bool Phone)
{
    Pcm Out=Room(3200,false);
    if (Phone)
    {
        // Сдвоенная вибрация телефона на лакированном столе, снятие
        // аппарата гасит последний дребезг. Без мелодии вызова.
        for (int At:{123,633,1651,2161})
        {
            const int Span=At==2161 ? 172:359;
            Place(Out,At,Span,.47,[=,Buzz=Air{},Angle=0.](int N) mutable
            {
                const double Spin=Soft(N,48*Ms)*Soft(Span*Ms-N,73*Ms);
                Angle+=Tau*(104.+49.*Spin)/Rate;
                const auto Edge=std::max(0.,std::sin(Angle)-.53);
                return Spin*(2680.*std::sin(Angle)+Edge*(4240.+7260.*Buzz.Band(Noise(N+At),.12,.71)));
            });
        }
        Rustle(Out,2240,496,.32,.74);
        Tap(Out,2381,.27,.73,157.);
        Tap(Out,2822,.15,.38,474.);
    }
    else
    {
        Rustle(Out,59,548,-.38,1.);
        Shoes(Out,481,-.21,.94);
        Shoes(Out,1092,.15,.83);
        Hinge(Out,1556,.45);
        Shoes(Out,1753,.63,.7);
        Tap(Out,2488,.69,1.05,96.);
        Tap(Out,2540,.71,.56,432.,true);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Music=nullptr)
{
    switch (Cue)
    {
    case Event::Arrival:case Event::Foyer:case Event::Stage:case Event::Start:
    case Event::Miss:return Detail::Prepare(Cue);
    case Event::Deal:case Event::Remix:case Event::Read:case Event::Refund:
    case Event::Receipts:return Detail::Performance(Cue,Music);
    case Event::Call:case Event::Close:return Detail::Exit(Cue==Event::Call);
    default:return {};
    }
}
}
