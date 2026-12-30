// Звуковой монтаж эпилога. Все источники — собственные шумы и отклики
// материалов. Абсолютное время сэмпла позволяет начать с любого плана.
#pragma once
#include "PosadkaRescue.h"
#include "PosadkaMaster.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace PosadkaSound
{
class FinaleTrack
{
    using Ending=PosadkaStory::Ending;
    using Campaign=PosadkaStory::Campaign;
    Ending Version=Ending::Pending;
    bool CutMix=false;
    int First=0,Cursor=0,Last=0;

    struct Stereo
    {
        double L=0.,R=0.;
        void Put(double Signal,double Pan)
        {
            L+=Signal*(1.-Pan);
            R+=Signal*(1.+Pan);
        }
    };

    // Интерполируемые полосы шума с независимыми затравками. У каждого
    // материала свой диапазон зёрен, никаких петель или аудиофайлов.
    static double Random(std::uint32_t I)
    {
        I^=I>>16; I*=0x7feb352dU; I^=I>>15; I*=0x846ca68bU; I^=I>>16;
        return double(I)/2147483648.-1.;
    }
    static double Grain(double T,double Hz,std::uint32_t Seed)
    {
        const double X=T*Hz;
        const auto N=std::uint32_t(X);
        const double F=X-N;
        const double A=Random(Seed+N);
        return A+(Random(Seed+N+1)-A)*F*F*(3.-2.*F);
    }
    static double Fade(double X)
    {
        X=std::clamp(X,0.,1.);
        return X*X*(3.-2.*X);
    }
    static double Window(double T,double Start,double End,double Edge)
    {
        return Fade((T-Start)/Edge)*Fade((End-T)/Edge);
    }
    static double Wave(double Phase) {return std::sin(6.283185307179586*Phase);}

    // Щелчок защёлки, контакт с крышей или движение ключа после касания.
    static double Knock(double T,double Weight)
    {
        if (T<0. || T>.48) return 0.;
        const double U=T*Weight;
        return Fade(T/.0006)*Fade((.48-T)/.08)*(
            .54*std::exp(-25.*U)*Wave(U*(113.-30.*U))+
            .25*std::exp(-15.*U)*Wave(U*187.6)+
            .14*std::exp(-36.*U)*Wave(U*367.9)+
            .64*std::exp(-103.*U)*Grain(T,8412.,32021));
    }
    static double Jingle(double T,double Size)
    {
        if (T<0. || T>.44) return 0.;
        const double U=T*Size;
        return Fade(T/.00035)*Fade((.44-T)/.07)*(
            std::exp(-143.*T)*Grain(T,22930.,8135)+
            std::exp(-16.*T)*(.31*Wave(2711.*U)+.19*Wave(4343.*U)+.17*Wave(6065.*U))+
            .2*std::exp(-23.*T)*Wave(8634.*U));
    }

    // Шорох дороги, ветер у сцены и глохнущий мотор на сходке.
    static Stereo Yard(double T)
    {
        Stereo S;
        const double Gust=.79+.25*Grain(T,1.32,47)+.11*Grain(T,4.32,152);
        S.Put(.031*Grain(T,189.,82331),0.);
        for (int I:{-1,1})
        {
            const std::uint32_t Seed=I<0 ? 1771:28031;
            S.Put(Gust*(.021*Grain(T,517.,Seed)+.011*Grain(T,1562.,Seed+100)+
                        .008*Grain(T,11188.,Seed+903)),I*.88);
        }
        if (T<4.)
        {
            const double Turn=T*(34.-T*.77)+.11*Grain(T,8.,72);
            S.Put(Fade((3.58-T)/.81)*(.051*Wave(Turn)+.07*Wave(2.*Turn)+
                  .022*Wave(3.*Turn)+.04*Grain(T,428.,9314)),.41);
            S.Put(.15*Knock(T-3.23,1.18)+.09*Knock(T-3.37,1.6),.42);
        }
        return S;
    }

    static void Gathering(Stereo& S,double T,bool Secret)
    {
        // Кнопка микрофона и перемещение у стоек. Гравий под ногами.
        S.Put(.14*Knock(T-1.76,4.)+.084*Knock(T-1.805,3.4),-.3);
        const double Step=T*1.81+.09*Grain(T,1.,3041);
        const double Heel=Step-std::floor(Step);
        const double Gravel=Window(T,9.4,15.1,1.1)*Window(Heel,.08,.68,.21);
        S.Put(Gravel*(.071*Grain(T,316.,215)+.052*Grain(T,6978.,9026)),(12.-T)*.15);
        if (Secret)
        {
            // Жест Утюга на стыке «раз» / «два». У второго касания
            // короче отклик панели, слышен ответ с другой стороны.
            S.Put(.46*Knock(T-7.38,.91)+.34*Knock(T-8.16,1.08),-.24);
            S.Put(.071*Knock(T-7.413,.89)+.059*Knock(T-8.193,1.04),.62);
            // Протяжка плёнки и разгон механизма показа на стене.
            if (T>12.15 && T<29.)
            {
                const double U=T-12.15;
                const double Perforation=U*24.-1.23*(1.-std::exp(-15.*U));
                const double Gate=Fade(1.-(Perforation-std::floor(Perforation))*4.);
                S.Put(Window(T,12.15,29.,.37)*(.063*Gate*Grain(T,8623.,726)+
                    .034*Grain(T,661.,20532)),.48);
            }
        }
        else
        {
            // Струя воздуха рядом с забором, два касания днищем
            // неровного асфальта. Касания короткие, колёса не блокируются.
            const double Travel=Window(T,19.12,24.71,.84);
            S.Put(Travel*.052*Grain(T,432.,1453),.15);
            const double Scrape=Window(T,20.47,21.87,.19)+.56*Window(T,22.65,23.15,.08);
            if (Scrape>0.)
            {
                const double GrainSize=.75+.39*Grain(T,33.,1305)+.13*Grain(T,173.,712);
                S.Put(Scrape*GrainSize*(.153*Grain(T,7991.,7103)+
                    .082*Grain(T,1329.,351)+.035*Wave(773.*T+2.*Grain(T,31.,12))),.28);
            }
            S.Put(.115*Knock(T-20.48,1.34)+.069*Knock(T-22.66,1.5),.19);
        }
        S.Put(.096*Knock(T-25.47,4.3),.21);
    }

    // Каспер убирает из эфира канал Грома. Уличный фон остаётся
    // непрерывным. Микрофон на стойке подключён к соседнему каналу.
    static void Mixer(Stereo& S,double T)
    {
        if (T<=8. || T>=19.) return;
        // Далёкий перегруженный рупор и наводка от сетевого блока.
        // По мере движения ползунка старый канал уходит в ноль.
        const double Travel=PosadkaStory::Rescue::Slide(T);
        if (Travel<1.)
        {
            const double Level=Fade((T-8.)/.35)*(1.-Travel)*(1.-Travel);
            const double Flutter=.78+.29*Grain(T,6.,4347)+.19*Grain(T,19.,4348);
            const double Buzz=.022*Wave(T*100.)+.014*Wave(T*200.)+.01*Wave(T*300.);
            S.Put(Level*(Buzz+Flutter*(.116*Grain(T,772.,7264)+.055*Grain(T,2240.,9301))),-.24);
            S.Put(Level*.027*Grain(T-.036,772.,7264),.68);
        }
        // Палец касается колпачка, ползунок шуршит в пазу, затем
        // останавливается у края. Треск контакта слышен только в движении.
        if (T>13.14 && T<14.14)
        {
            S.Put(.17*Knock(T-13.14,3.6)+.31*Knock(T-13.66,4.2),.32);
            const double Drag=4.*Travel*(1.-Travel);
            const double Dirt=std::max(0.,Grain(T,83.,3101));
            S.Put(Drag*(.058*Grain(T,1278.,935)+(.075+.16*Dirt)*Grain(T,9550.,6021)),.37);
        }
        // Слабое шипение открытой линии, подвижка стойки, затем пара
        // несинхронных хлопков из первого ряда в ответ на строчку Царёва.
        const double Live=Window(T,13.78,19.,.29);
        S.Put(Live*(.021*Grain(T,11752.,491)+.028*Grain(T,518.,1141)),.08);
        S.Put(.13*Knock(T-14.07,1.42)+.058*Knock(T-14.14,1.97),.12);
        for (int I:{0,1})
        {
            const double U=T-(I ? 18.29:18.12);
            if (U<=0. || U>=.17) continue;
            const double Air=.16*Grain(U,2570.,930+I)+.18*Grain(U,9820.,511+I);
            S.Put(Fade(U/.001)*Fade((.17-U)/.06)*std::exp(-41.*U)*Air,I ? -.63:.45);
        }
    }

    static void Collision(Stereo& S,double T,bool Van)
    {
        if (T<Impact)
        {
            const double Approach=Window(T,Van ? 12.9:15.37,Impact,.28)*Fade((T-12.)/7.);
            const double Pitch=T*(Van ? 30.+T*1.11:21.+T*1.66);
            S.Put(Approach*(.184*Grain(T,265.,196)+.093*Wave(Pitch*2.+.07*Grain(T,9.,331))+
                  .065*Grain(T,2804.,2350)),Van ? .33:-.31);
            const double Brake=Fade((T-(Van ? 16.42:16.89))/.36)*Fade((Impact-T)/.018);
            if (Brake>0.)
            {
                // Две шумовые полосы протектора. Дрейф фазы создаёт
                // прерывистый визг при переходе от качения к скольжению.
                const double U=T-16.;
                const double Slip=.81+.19*Grain(T,16.,140)+.09*Grain(T,91.,6005);
                const double Whine=U*((Van ? 1263.:1434.)-73.*U)+1.35*Grain(T,84.,222);
                S.Put(Brake*Slip*(.114*Wave(Whine)+.14*Grain(T,5135.,9954)+
                    .075*Wave(.741*Whine+.63*Grain(T,137.,812))),.44-U*.21);
            }
        }
        const double D=T-Impact;
        if (D>=0. && D<.58)
        {
            // Два разных рисунка удара. Фургон оставляет длинный
            // металлический хвост, у Читырки короткий глухой отклик.
            const double Mass=Van ? .72:.87;
            S.Put(.93*Knock(D,Mass)+.59*std::exp(-14.*D)*Wave(D*(63.-32.*D))+
                  .65*Fade(D/.001)*std::exp(-18.*D)*Grain(D,568.,1122),0.);
            if (Van)
            {
                S.Put(.37*Knock(D-.094,1.13)+.26*Knock(D-.156,1.76),.37);
                S.Put(Window(D,.015,.46,.041)*std::exp(-5.*D)*
                    (.46*Grain(D,7065.,7)+.18*Wave(584.*D+.25*Grain(D,160.,738))),-.32);
            }
            else S.Put(.19*Knock(D-.071,1.85),-.18);
        }
        // Резкий провал после удара и медленный возврат дальних звуков.
        const double Quiet=Fade((19.61-T)/.104)+.39*Fade((T-21.58)/1.1);
        S.L*=Quiet; S.R*=Quiet;
        if (Van)
        {
            // В кадре только ключи Царёва, их принимает Утюг.
            S.Put(.19*Jingle(T-26.83,.92)+.142*Jingle(T-26.884,1.02)+
                  .096*Jingle(T-27.016,.93),-.34);
            S.Put(.155*Jingle(T-28.14,1.05)+.072*Jingle(T-28.202,.98),.19);
        }
    }

    static std::int16_t PCM(double V)
    {
        // Мягкое ограничение тяжёлого удара, без переполнения int16.
        return std::int16_t(30200.*V/std::sqrt(1.+V*V));
    }
    static int At(double Time) {return int(Time*Rate+.5);}

public:
    static constexpr double Impact=19.15;
    static constexpr int Rate=32000,Channels=2,Buffer=Rate*8/100;
    static bool Enabled(const Campaign& C,bool Focus)
    {
        return Focus && PosadkaStory::Finale(C) && C.Final!=Ending::Pending &&
            C.Time>=0. && C.Time<C.Duration();
    }
    // Сопоставляем очередь именно с позицией чтения. Нормальный пакет
    // аудиопотока не меняет ход монтажа. Пропуск, возврат и перемотка
    // требуют новой очереди без единого кадра прежнего эпилога.
    bool Restart(const Campaign& C,int Pending) const
    {
        const int Now=At(C.Time);
        return Version!=C.Final || CutMix!=PosadkaStory::Rescue::Mixer(C) || Now<Last || std::abs(Cursor-Pending-Now)>Rate/10;
    }
    void Start(const Campaign& C)
    {
        Version=C.Final;
        CutMix=PosadkaStory::Rescue::Mixer(C);
        Cursor=First=Last=At(C.Time);
    }
    // Только в обычной премьере. Вмешательство Каспера, гибель друга
    // и сверка стуков с записью в тайном финале требуют чистого фона.
    void Playback(const Campaign& C,const Master& Tape,int Count,std::int16_t* Output) const
    {
        using PosadkaStory::Job;
        static_assert(Rate==32000 && Channels==2);
        if (Version==Ending::Premiere && PosadkaStory::Finale(C) && !C.WitnessStopsLive() &&
            C.Mix!=Job::Missed && Count>0)
            Tape.Premiere(Output,Count,Cursor-Count,C.Mix==Job::Kept);
    }
    int Fill(const Campaign& C,int Pending,std::int16_t* Output)
    {
        Last=At(C.Time);
        const int Count=std::min(Buffer-std::clamp(Pending,0,Buffer),At(C.Duration())-Cursor);
        const bool Trouble=C.Tragedy();
        for (int I=0;I<Count;++I,++Cursor)
        {
            const double T=double(Cursor)/Rate;
            Stereo S=Yard(T);
            if (Trouble) Collision(S,T,Version==Ending::UtyugAlone);
            else Gathering(S,T,Version==Ending::SecondTake);
            if (CutMix) Mixer(S,T);
            const double Gain=Fade((Cursor-First)/(.006*Rate))*Fade((C.Duration()-T)/.51);
            Output[2*I]=PCM(S.L*Gain);
            Output[2*I+1]=PCM(S.R*Gain);
        }
        return Count;
    }
};
}
