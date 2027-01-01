// Развязка между выбором о Вите и финальным решением. Состояние
// постановки временное. Подход к башне можно переиграть с любой записи №93.
#pragma once
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSummit
{
enum class Phase {Off,Approach,Hold,Land,Abort,Cross,Relay,Listen,Unlock,End,Office,Choice,Chime,Grab,Leave,Done,Arrival,Select,Confirm,Answer,Stairs,Wave,Apart,Years,Shore,Reply,Bog,Order,Departure,Tape,Legacy,LastFrame};
struct Line {const char* Key;int Actor;const char* Text;};
enum Word {Quiet,Deal,Bridge,Roma,Call,Wind,Marks,Slow,Down,Reader,Together,Record,Pair,Beat,Inside,
    Again,NoKeys,Nod,Recognise,Flash,Number,Adlib,NowGrab,Reach,DealExit,Stairs,TowerExit,Draw,Echo,CarExit,
    EndHorn,EndBlock,EndPromise,EndFlow,EndDebt,EndShore,EndApart,EndDownNow,EndOpen,EndWaitHere,EndTakeCar,EndCover,EndLower,EndBreak,EndPace,EndWater,EndBreathe,EndEscape,EndForget,EndDrawFire,EndName,EndTwoWays,EndLastKey,Last};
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
    {"m93_car",2,"Уезжайте! К мосту, живо."},
    {"m93_end_horn",5,"Царёв! Диск на землю. Оба!"},
    {"m93_end_block",2,"Мост закрыли с двух сторон."},
    {"m93_end_promise",1,"Он же слово дал. Помнишь?"},
    {"m93_end_flow",1,"Слышишь воду? Несёт к депо."},
    {"m93_end_debt",0,"Витя за нас не решает."},
    {"m93_end_shore",0,"У депо Читырку варили."},
    {"m93_end_apart",0,"Ключи оставь. Дальше сам."},
    {"m93_end_downnow",1,"Кладу ключи. Не стреляйте!"},
    {"m93_end_open",0,"Вить, мы выходим. Оба."},
    {"m93_end_waithere",1,"Хорошо. Я здесь. Давай."},
    {"m93_end_takecar",0,"Заведи её хоть раз за меня."},
    {"m93_end_cover",1,"Тебе спину кто прикроет?"},
    {"m93_end_lower",0,"Утюг, ляг! Я же просил."},
    {"m93_end_break",1,"Между щитами. За мной!"},
    {"m93_end_pace",0,"Слева от тебя. Давай."},
    {"m93_end_water",1,"До опоры вместе. Прыгаем?"},
    {"m93_end_breathe",0,"На три. Вдохни поглубже."},
    {"m93_end_escape",0,"Я ухожу. Не иди за мной."},
    {"m93_end_forget",1,"А ты и не оглядывайся."},
    {"m93_end_drawfire",0,"Беги. Они смотрят на меня."},
    {"m93_end_name",1,"Царь, ты чего? Царь!"},
    {"m93_end_twoways",0,"Я налево. Ты к гаражам."},
    {"m93_end_lastkey",1,"Запасной под ковриком."}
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
    double ArrivalAt=0.,StairsStep=0.;
    // Временная копия истории. Запись профиля по-прежнему только после
    // проверки финального кадра. Ритм управляет совместным движением.
    PosadkaChapters::Facts Past{};
    int WaveEnding=0;
    // Только для принятого решения. Не добавляем флаг в сохранение.
    bool MoneyForCar=false;
    bool AtLegacy() const {return Now==Phase::Legacy || (Now==Phase::LastFrame && MoneyForCar);}
    double LegacyTime() const {return Now==Phase::LastFrame ? 6.:T;}
    // Вариант прорыва доступен обоим друзьям на мосту при любом профиле.
    // Предварительный расчёт нужен только для загрузки реквизита.
    bool CanLegacy() const
    {
        using namespace PosadkaChapters;
        if (!AtBridge()) return false;
        const auto End=Resolve(Vitya::Shoot,Decision::Charge,Past);
        return End && End->MoneyForCar;
    }
    bool NeedsCar() const {return CanLegacy() || CanMeet();}
    bool Rhythm=false,TriedBeat=false;
    bool AtApart() const {return Now==Phase::Apart || (Now==Phase::LastFrame && Split);}
    double ApartTime() const {return Now==Phase::LastFrame ? 9.:T;}
    // По профилю загружаем одну площадку в конце заплыва либо ни одной.
    // Это прогноз для геометрии, финальный выбор всё равно делает игрок.
    bool CanSwimTo(PosadkaChapters::Ending Result) const
    {
        using namespace PosadkaChapters;
        if (!AtBridge()) return false;
        const auto End=Resolve(Vitya::Shoot,Decision::Swim,Past);
        return End && End->Id==Result;
    }
    bool CanMeet() const {return CanSwimTo(PosadkaChapters::Ending::TwoYearsLater);}
    bool CanReach() const {return CanSwimTo(PosadkaChapters::Ending::TakeBlame);}
    bool Reached() const {return WaveEnding==int(PosadkaChapters::Ending::TakeBlame);}
    bool AtShore() const {return Now==Phase::Shore || Now==Phase::Reply || (Now==Phase::LastFrame && Reached());}
    double ShoreTime() const {return Now==Phase::LastFrame ? 6.:Now==Phase::Reply ? T+3.:T;}
    // Утюг может предупредить друга или остаться незамеченным.
    // Решение принимаем до замаха, чтобы не оборвать движение руки на склейке.
    bool Knocked=false;
    static constexpr double Deadline=2.6;
    // В №91 игрок уже отбил паузу Антона через стену. Утюг узнаёт ритм раньше.
    double Offer() const {return Answered ? .2:.4;}
    bool CanKnock() const {return Now==Phase::Shore && !Knocked && T>=Offer()-1.e-6 && T<=Deadline+1.e-6;}
    bool Reunited() const {return WaveEnding==int(PosadkaChapters::Ending::TwoYearsLater);}
    bool AtYears() const {return Now==Phase::Years || (Now==Phase::LastFrame && Reunited());}
    double YearsTime() const {return Now==Phase::LastFrame ? 12.:T;}
    bool AtWave() const {return Now==Phase::Wave || (Now==Phase::LastFrame && WaveEnding!=0 && !MoneyForCar && !Reunited() && !Reached());}
    double WaveTime() const {return Now==Phase::LastFrame ? 12.:T;}
    bool OnWaveBeat() const {return Now==Phase::Wave && std::abs(T-1.65)<=.33+1.e-6;}
    bool AtBridge() const {return !DealMade && !Split;}
    int Pick=0;
    bool Split=false;
    bool AtTower() const {return DealMade && !Split;}
    bool AtStairs() const {return Now==Phase::Stairs;}
    // «Сторона Б». Утюг разрешает выпуск демо, пока оба ещё за укрытием.
    // Подписи на записи из зала зависят от выхода Царёва в №48.
    bool CopyTape=false,DuoCredit=false;
    bool CanCopy() const {return Now==Phase::Confirm && AtTower() && Pick==3;}
    bool AtTape() const {return Now==Phase::Tape || (Now==Phase::LastFrame && AtTower() && Pick==3);}
    double TapeTime() const {return Now==Phase::LastFrame ? 6.:T;}
    int TapeCue() const {return !CopyTape ? 49:DuoCredit ? 51:50;}
    // Утюг решает до выхода из укрытия. Запись не меняет участь друзей.
    bool Feed=false;
    bool CanFeed() const {return Now==Phase::Confirm && AtTower() && Pick==1;}
    bool AtBog() const {return Now==Phase::Bog || (Now==Phase::LastFrame && AtTower() && Pick==1);}
    // «Жертва Царёва». Утюг берёт заказ при любом ответе. Он сам решает,
    // останется ли в гараже след его поездки. Рома знает о нём только после №86.
    bool ShareRun=false;
    bool AtStay() const
    {
        return Now==Phase::Order || Now==Phase::Departure || (Now==Phase::LastFrame && AtTower() && Pick==2);
    }
    double StayTime() const {return Now==Phase::LastFrame ? 9.:Now==Phase::Departure ? T+3.:T;}
    static constexpr double Ring=.50,Lock=2.55;
    bool CanShare() const {return Now==Phase::Order && !ShareRun && T>=Ring-1.e-6 && T<=Lock+1.e-6;}
    int RunCue() const {return !ShareRun ? 46:Known ? 48:47;}
    double BogTime() const {return Now==Phase::LastFrame ? 6.:T;}
    int Delivery() const {return !Feed ? 41:!Known ? 42:Protocol ? 44:43;}
    double StairsTime() const {return Now==Phase::LastFrame ? 9.:T;}
    bool LastScene() const {return Now>=Phase::Arrival;}
    bool Interior() const {return Now>=Phase::Office && Now<=Phase::Done;}
    PosadkaChapters::Trust Bond=PosadkaChapters::Trust::Partners;
    double ChoiceAt=0.;
    auto Options() const
    {
        using namespace PosadkaChapters;
        return Choices(DealMade ? Vitya::Deal:Vitya::Shoot,Bond);
    }
    bool SwitchBack() const {return Now==Phase::Select && Split && Pass;}
    bool CanAgree() const {return Now==Phase::Confirm && Clock-ChoiceAt>=.4-1.e-6;}
    bool CanDistract() const {return Phone || Protocol || Tries>=2;}
    bool Active() const {return Now!=Phase::Off;}
    bool Walking() const {return Now>=Phase::Cross;}
    bool WantsFriend() const {return Pass;}
    bool Loop() const {return Now==Phase::Hold || Now==Phase::Relay || Now==Phase::Listen || Now==Phase::Choice ||
        Now==Phase::Select || Now==Phase::Confirm;}
    void Begin(const PosadkaChapters::Reading& B)
    {
        *this={};
        if (B.Page!=93 || (B.Choice[92]!=1 && B.Choice[92]!=2)) return;
        Past=B.History();Bond=Past.Bond;Split=Bond==PosadkaChapters::Trust::Split;
        Phone=B.HasLawyerCall();DealMade=B.First(92);Known=B.Extra(86);Protocol=B.Extra(91);Answered=B.Answered;
        DuoCredit=B.BothNamed;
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
        case Phase::Arrival:return DealMade ? 16:17;
        case Phase::Select:return DealMade ? 18:19;
        case Phase::Confirm:return DealMade ? 20:21;
        case Phase::Answer:return DealMade ? 22:23;
        case Phase::Bog:return Delivery();
        case Phase::Order:return 45;
        case Phase::Departure:return RunCue();
        case Phase::Tape:return TapeCue();
        case Phase::Stairs:return 23+Pick;
        case Phase::Wave:return 23+WaveEnding;
        case Phase::Years:return 37;
        case Phase::Legacy:return 52;
        case Phase::Shore:return 38;
        case Phase::Reply:return Knocked ? 40:39;
        case Phase::Apart:return (DealMade ? 30:33)+Pick;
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
        case Phase::Arrival:
            if (!Part) return DealMade ? EndHorn:EndBlock;
            if (Part==1) return DealMade ? EndPromise:EndFlow;
            return Split ? EndApart:DealMade ? EndDebt:EndShore;
        case Phase::Answer:
        {
            using D=PosadkaChapters::Decision;
            const auto List=Options();
            if (Pick<1 || Pick>int(List.size())) return Quiet;
            switch (List[Pick-1])
            {
            case D::Surrender:return Part ? EndOpen:EndDownNow;
            case D::StayDown:return Part ? EndTakeCar:EndWaitHere;
            case D::Defend:return Part ? EndLower:EndCover;
            case D::Charge:return Part ? EndPace:EndBreak;
            case D::Swim:return Part ? EndBreathe:EndWater;
            case D::LeaveAlone:return Part ? EndForget:EndEscape;
            case D::CoverUtyug:return Part ? EndName:EndDrawFire;
            case D::GoSeparateWays:return Part ? EndLastKey:EndTwoWays;
            }
            return Quiet;
        }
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
    double Duration() const {return Now==Phase::Order || Now==Phase::Shore || Now==Phase::Reply ? 3.:Now==Phase::Wave || Now==Phase::Years ? 12.:Now==Phase::Approach || Now==Phase::Office || Now==Phase::Leave || Now==Phase::Arrival || Now==Phase::Stairs || Now==Phase::Apart ? 9.:
        Now==Phase::Abort || Now==Phase::Unlock || Now==Phase::Chime || Now==Phase::Confirm ? 3.:6.;}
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
        if (Next==Phase::Arrival) ArrivalAt=Clock;
    }
    // Два входа в одну и ту же сцену. Страница 93 остаётся контрольной
    // точкой, пока не закончился ответ и игра не проверила камеру.
    bool Arrive()
    {
        if (Now!=Phase::Done && Now!=Phase::Approach && (!LastScene() || Now==Phase::LastFrame)) return false;
        Pick=0;WaveEnding=0;MoneyForCar=ShareRun=Feed=CopyTape=Knocked=Rhythm=TriedBeat=false;
        Pass=true;Blocked=false;Cut(Phase::Arrival);
        return true;
    }
    bool Decide(int Number,bool Agree,bool Cancel)
    {
        if (Now==Phase::Select && !SwitchBack() && Number>=1 && Number<=int(Options().size()))
        {
            Feed=CopyTape=false;Pick=Number;ChoiceAt=Clock;Cut(Phase::Confirm);return true;
        }
        if (Now==Phase::Confirm && Cancel) {Feed=CopyTape=false;Pick=0;Cut(Phase::Select);return true;}
        if (Agree && CanAgree())
        {
            if (AtBridge())
            {
                const auto List=Options();
                if (Pick<1 || Pick>int(List.size())) return false;
                const auto Result=PosadkaChapters::Resolve(PosadkaChapters::Vitya::Shoot,List[Pick-1],Past);
                if (!Result) return false;
                WaveEnding=int(Result->Id);
                MoneyForCar=Result->MoneyForCar;
            }
            Cut(Phase::Answer);
            return true;
        }
        return false;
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
        if (!Active() || Now==Phase::End || Now==Phase::Done || Now==Phase::LastFrame || !std::isfinite(Dt) || Dt<=0.) return false;
        const double Step=std::min(.1,Dt);
        if (Hit && CanFeed()) Feed=!Feed;
        if (Hit && CanCopy()) CopyTape=!CopyTape;
        if (Hit && CanShare()) ShareRun=true;
        if (Now==Phase::Choice && (Axis<0 || (Axis>0 && CanDistract())))
        {
            Distract=Axis>0;Signal=false;Pressed=false;SignalAt=0.;
            Cut(Distract ? Phase::Grab:Phase::Chime);
            return true;
        }
        if (Hit && CanKnock()) Knocked=true;
        if (Now==Phase::Wave && Hit && !TriedBeat && T<2.)
        {
            TriedBeat=true;
            Rhythm=OnWaveBeat();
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
        StairsStep=(Now==Phase::Stairs || Now==Phase::Wave || Now==Phase::Years || Now==Phase::Apart) ? Step:0.;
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
        case Phase::Arrival:Cut(Phase::Select);break;
        case Phase::Answer:Cut(Split ? Phase::Apart:AtTower() ? Phase::Stairs:Phase::Wave);break;
        case Phase::Wave:Cut(Reunited() ? Phase::Years:Reached() ? Phase::Shore:MoneyForCar ? Phase::Legacy:Phase::LastFrame);break;
        case Phase::Shore:Cut(Phase::Reply);break;
        case Phase::Stairs:Cut(Pick==1 ? Phase::Bog:Pick==2 ? Phase::Order:Phase::Tape);break;
        case Phase::Order:Cut(Phase::Departure);break;
        case Phase::Departure:
        case Phase::Tape:
        case Phase::Reply:
        case Phase::Legacy:
        case Phase::Years:
        case Phase::Apart:
        case Phase::Bog:Cut(Phase::LastFrame);break;
        default:T=0.;break;
        }
        return true;
    }
};
}
