// Развязка между выбором о Вите и финальным решением. Состояние
// постановки временное. Подход к башне можно переиграть с любой записи №93.
#pragma once
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSummit
{
enum class Phase {Off,Approach,Hold,Land,Abort,Cross,Relay,Listen,Unlock,End,Office,Choice,Chime,Grab,Leave,Done};
struct Line {const char* Key;int Actor;const char* Text;};
enum Word {Quiet,Deal,Bridge,Roma,Call,Wind,Marks,Slow,Down,Reader,Together,Record,Pair,Beat,Inside,
    Again,NoKeys,Nod,Recognise,Flash,Number,Adlib,NowGrab,Reach,DealExit,Stairs,TowerExit,Draw,Echo,CarExit,Last};
inline constexpr Line Lines[]{
    {"",-1,""},
    {"m93_deal",2,"Витя у башни. Диск у Гоши."},
    {"m93_bridge",2,"К мосту тянут машины. Живо."},
    {"m93_roma",3,"Я у щита. Узнаёте два огня?"},
    {"m93_call",3,"На крыше два огня. Веду вас."},
    {"m93_wind",1,"Сносит. Держи между огней."},
    {"m93_marks",0,"Сажаю. Смотри за дверью."},
    {"m93_slow",1,"Ещё метр. Плавно, Царь."},
    {"m93_down",2,"Выше! Уходи на круг."},
    {"m93_reader",3,"У двери старый код. Помнишь?"},
    {"m93_together",2,"Жду условный. Замок на мне."},
    {"m93_record",1,"Диск и запись. Оба, слышишь?"},
    {"m93_pair",0,"Сюда вместе. И назад вместе."},
    {"m93_beat",1,"Как в первом мешапе. Помню."},
    {"m93_inside",3,"Открою. Он в кабинете."},
    {"m93_again",4,"Я же сказал. Парня оставить."},
    {"m93_nokeys",0,"Ключи отдам. Друга — нет."},
    {"m93_cue",1,"За третьим. По моему кивку."},
    {"m93_recognise",1,"Слышишь? Как в том звонке."},
    {"m93_flash",1,"Адвокат звонил отсюда."},
    {"m93_number",1,"Номер протокола напомнить?"},
    {"m93_adlib",1,"А трек ты хоть дослушал?"},
    {"m93_now",1,"Царь, под руку. Сейчас."},
    {"m93_reach",0,"Забрал. Отходим."},
    {"m93_deal_exit",4,"Внизу вас ждёт Витя."},
    {"m93_stairs",3,"К лифту нельзя. По лестнице."},
    {"m93_tower",0,"За мной. Диск у меня."},
    {"m93_draw",4,"Брось диск! Я не промахнусь."},
    {"m93_echo",1,"Царь… Я в него попал."},
    {"m93_car",2,"Уезжайте! К мосту, живо."}
};
inline constexpr int LimitMs=2700;
static_assert(std::size(Lines)==Last);
inline double Smooth(double T)
{
    T=std::clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}
struct Take
{
    Phase Now=Phase::Off;
    double T=0.,Clock=0.,WalkAt=0.,Offset=0.,Speed=0.,StartOffset=0.,StartSpeed=0.;
    int Attempts=0,Misses=0,Taps=0;
    bool DealMade=false,Known=false,Protocol=false,Answered=false,Pass=false,CodeUsed=false,Blocked=false;
    bool Phone=false,Distract=false,Signal=false,Pressed=false;
    double SignalAt=0.;
    int Tries=0;
    bool Interior() const {return Now>=Phase::Office;}
    bool CanDistract() const {return Phone || Protocol || Tries>=2;}
    bool Active() const {return Now!=Phase::Off;}
    bool Walking() const {return Now>=Phase::Cross;}
    bool WantsFriend() const {return Pass;}
    bool Loop() const {return Now==Phase::Hold || Now==Phase::Relay || Now==Phase::Listen || Now==Phase::Choice;}
    void Begin(const PosadkaChapters::Reading& B)
    {
        *this={};
        if (B.Page!=93 || (B.Choice[92]!=1 && B.Choice[92]!=2)) return;
        Phone=B.HasLawyerCall();DealMade=B.First(92);Known=B.Extra(86);Protocol=B.Extra(91);Answered=B.Answered;
        Offset=DealMade ? 182.:-182.;
        Now=Phase::Approach;
    }
    int Cue() const
    {
        switch (Now)
        {
        case Phase::Approach:return 1;
        case Phase::Hold:return 2;
        case Phase::Land:return 3;
        case Phase::Abort:return 4;
        case Phase::Cross:return 5;
        case Phase::Unlock:return CodeUsed ? 8:6;
        case Phase::Relay:case Phase::Listen:return 7;
        case Phase::Office:return 9;
        case Phase::Choice:return 10;
        case Phase::Chime:return 11;
        case Phase::Grab:return Distract ? 15:12;
        case Phase::Leave:return DealMade ? 13:14;
        default:return 0;
        }
    }
    Word Phrase(int Part) const
    {
        switch (Now)
        {
        case Phase::Approach:
            if (!Part) return DealMade ? Deal:Bridge;
            if (Part==1) return Known ? Roma:Call;
            return Wind;
        case Phase::Land:return Part ? Slow:Marks;
        case Phase::Abort:return Down;
        case Phase::Cross:
            if (!Part) return Known ? Reader:Together;
            return Protocol ? Record:Answered ? Beat:Pair;
        case Phase::Unlock:return Inside;
        case Phase::Office:return Part==0 ? Again:Part==1 ? NoKeys:Phone ? Recognise:Nod;
        case Phase::Grab:
            if (Part==1) return DealMade ? Reach:Draw;
            return !Distract ? NowGrab:Protocol ? Number:Phone ? Flash:Adlib;
        case Phase::Leave:
            if (DealMade) return Part==0 ? DealExit:Part==1 ? Stairs:TowerExit;
            return Part==0 ? Quiet:Part==1 ? Echo:CarExit;
        default:return Quiet;
        }
    }
    const Line& Speak() const
    {
        return Lines[std::fmod(T+.000001,3.)<LimitMs*.001 ? Phrase(int((T+.000001)/3.)):Quiet];
    }
    double Duration() const {return Now==Phase::Approach || Now==Phase::Office || Now==Phase::Leave ? 9.:
        Now==Phase::Abort || Now==Phase::Unlock || Now==Phase::Chime ? 3.:6.;}
    bool Ready() const {return Now==Phase::Hold && std::abs(Offset)<=42. && std::abs(Speed)<=48.;}
    double SignalWidth() const {return Tries>=2 ? .4:Phone ? .3:.21;}
    bool OnSignal() const {return Now==Phase::Chime && std::abs(T-1.65)<=SignalWidth()+1.e-6;}
    double BeatAt() const {return 1.5+.75*Taps;}
    double Width() const {return Misses<2 ? .22:.36;}
    bool OnBeat() const {return Now==Phase::Listen && std::abs(T-BeatAt())<=Width()+1.e-6;}
    double WalkTime() const
    {
        if (!CodeUsed && (Now==Phase::Unlock || Now==Phase::End)) return 100.+(Now==Phase::End ? 3.:T);
        const double E=std::max(0.,Clock-WalkAt);
        return E<6. ? E:6.+std::fmod(E-6.,6.);
    }
    void Cut(Phase Next)
    {
        T=0.;Now=Next;
        if (Next==Phase::Cross) WalkAt=Clock;
    }
    bool EnterOffice()
    {
        if (Now!=Phase::End || !Pass) return false;
        Cut(Phase::Office);
        return true;
    }
    void Handover(bool Swapped)
    {
        if (Now!=Phase::Relay) return;
        Blocked=!Swapped;
        if (Swapped) {Pass=true;Cut(Phase::Listen);}
    }
    // Триммер даёт ограниченную боковую скорость. После отпускания
    // управляющее усилие гасится. Ошибиться можно и над центром площадки.
    void Drift(double Dt,int Axis)
    {
        const int Steps=std::max(1,int(std::ceil(120.*Dt-1.e-5)));
        const double H=Dt/Steps;
        for (int I=0;I<Steps;++I)
        {
            const double A=Clock+I*H;
            const double Gust=(Attempts>1 ? 11.:25.)*std::sin(1.6*A)+8.*std::sin(4.3*A);
            const double Accel=std::clamp(3.*(Axis*137.+Gust-Speed),-265.,265.);
            Speed+=Accel*H;
            Offset=std::clamp(Offset+H*Speed,-340.,340.);
            if (std::abs(Offset)>=340. && Offset*Speed>0.) Speed=0.;
        }
    }
    // Возвращает признак нового звукового блока, включая повтор ожидания.
    bool Advance(double Dt,int Axis,bool Hit,bool Alternate)
    {
        if (!Active() || Now==Phase::End || Now==Phase::Done || !std::isfinite(Dt) || Dt<=0.) return false;
        const double Step=std::min(.1,Dt);
        if (Now==Phase::Choice && (Axis<0 || (Axis>0 && CanDistract())))
        {
            Distract=Axis>0;Signal=false;Pressed=false;SignalAt=0.;
            Cut(Distract ? Phase::Grab:Phase::Chime);
            return true;
        }
        if (Now==Phase::Chime && Hit && !Signal)
        {
            // Первое нажатие решает попытку. Пауза и хвост боя доигрываются.
            if (!Pressed && OnSignal()) {Signal=true;SignalAt=T;}
            Pressed=true;
        }
        if (Now==Phase::Hold)
        {
            if (Hit)
            {
                StartOffset=Offset;StartSpeed=Speed;
                if (Ready()) Cut(Phase::Land);
                else {++Attempts;Cut(Phase::Abort);}
                return true;
            }
            Drift(Step,std::clamp(Axis,-1,1));
        }
        if (Now==Phase::Listen)
        {
            if (Alternate && Known && !Taps) {CodeUsed=true;Cut(Phase::Unlock);return true;}
            if (Hit)
            {
                if (!OnBeat()) {++Misses;Taps=0;T=0.;return true;}
                if (++Taps==2) {Cut(Phase::Unlock);return true;}
            }
            if (T>BeatAt()+Width()) {++Misses;Taps=0;T=0.;return true;}
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Land || Now==Phase::Abort)
        {
            const bool Low=Now==Phase::Land;
            const double Target=Low ? 0.:StartOffset*.64;
            const double U=std::min(1.,T/(Low ? 4.5:3.));
            Offset=StartOffset+(Target-StartOffset)*Smooth(U)+StartSpeed*T*(1.-U)*(1.-U)*(1.-U);
        }
        if (T+1.e-6<Duration()) return false;
        switch (Now)
        {
        case Phase::Approach:case Phase::Abort:Speed=0.;Cut(Phase::Hold);break;
        case Phase::Land:Speed=Offset=0.;Cut(Phase::Cross);break;
        case Phase::Cross:Cut(Phase::Relay);break;
        case Phase::Unlock:Cut(Phase::End);break;
        case Phase::Office:Cut(Phase::Choice);break;
        case Phase::Chime:
            if (Signal) Cut(Phase::Grab);
            else {++Tries;Cut(Phase::Choice);}
            break;
        case Phase::Grab:Cut(Phase::Leave);break;
        case Phase::Leave:Cut(Phase::Done);break;
        default:T=0.;break;
        }
        return true;
    }
};
}
