// №26. Вики за дверью раздачи. Игрок у стойки за Утюга.
// Время и жесты живут только в сцене. Журнал меняется после подтверждения.
#pragma once
#include "PosadkaChapters.h"

namespace PosadkaShift
{
enum class Phase { Closed,Greeting,Search,Inspect,Slide,Catch,Spill,Dispute,Decide,Reply,Address,Review };
struct Input
{
    int Pick=0,Step=0;
    bool Act=false;
};
struct Take
{
    Phase Now=Phase::Closed;
    double T=0.,Clock=0.,Spare=0.;
    int News=0,Target=0,Selected=0,Previous=0,Choice=0;
    bool Host=false,Trusted=false,Hurt=false,Caught=false,Wrong=false,Pressed=false;
    bool Active() const {return Now!=Phase::Closed;}
    bool Ready() const {return Now==Phase::Review && Choice!=0;}
    bool Clean() const {return Caught && !Wrong && (Choice==1 || Choice==3);}
    bool Window() const {return Now==Phase::Slide && !Pressed && T>=.65-1.e-6 && T<(Hurt ? 1.10:1.25)-1.e-6;}
    void Cut(Phase Next){Now=Next;T=0.;}
    void Begin(const PosadkaChapters::Reading& B)
    {
        *this={};
        if (B.Page!=26) return;
        News=B.Choice[25];
        Target=News==1 ? 0:News==2 ? 2:1;
        Host=B.Choice[23]==2;
        Trusted=B.OptionsNow().Count()==3;
        Hurt=B.Choice[21]==2;
        // При каждом входе палец у соседнего чека. Нельзя решить задачу серией E.
        Selected=Previous=Target==1 ? 0:1;
        Cut(Phase::Greeting);
    }
    void Advance(double Dt,Input Key={})
    {
        if (!Active() || !std::isfinite(Dt) || !(Dt>0.)) return;
        if (Now==Phase::Search && T>=.25-1.e-6)
        {
            if (Key.Step)
            {
                Previous=Selected;
                Selected=(Selected+3+std::clamp(Key.Step,-1,1))%3;
                T=0.;
            }
            else if (Key.Act)
            {
                Wrong|=Selected!=Target;
                Cut(Phase::Inspect);
            }
        }
        else if (Now==Phase::Slide && Key.Act && !Pressed)
        {
            Caught=Window();
            Pressed=true;
        }
        else if (Now==Phase::Decide && Key.Pick>=1 && Key.Pick<=(Trusted ? 3:2))
        {
            Choice=Key.Pick;
            Cut(Phase::Reply);
        }
        Spare+=std::min(Dt,.1);
        constexpr double Tick=1./120.;
        while (Spare>=Tick-1.e-9)
        {
            Spare-=Tick;Clock+=Tick;T+=Tick;
            switch (Now)
            {
            case Phase::Greeting:if (T>=3.-1.e-7) Cut(Phase::Search);break;
            case Phase::Inspect:
                if (T>=1.4-1.e-7)
                {
                    Previous=Selected;
                    Cut(Selected==Target ? Phase::Slide:Phase::Search);
                }
                break;
            case Phase::Slide:if (T>=1.5-1.e-7) Cut(Caught ? Phase::Catch:Phase::Spill);break;
            case Phase::Catch:case Phase::Spill:if (T>=2.3-1.e-7) Cut(Phase::Dispute);break;
            case Phase::Dispute:if (T>=2.65-1.e-7) Cut(Phase::Decide);break;
            case Phase::Reply:if (T>=3.-1.e-7) Cut(Phase::Address);break;
            case Phase::Address:if (T>=3.4-1.e-7) Cut(Phase::Review);break;
            default:break;
            }
        }
    }
};
inline const char* Request(int Target)
{
    return Target==0 ? "Чай и пирог. Заплатил 180 рублей.":
        Target==1 ? "Два чая и тост. Заплатил 260 рублей.":"Борщ и чай. Заплатил 320 рублей.";
}
inline const char* Ticket(int Index)
{
    return Index==0 ? "34    /    180 ₽":Index==1 ? "35    /    260 ₽":"36    /    320 ₽";
}
inline const char* Who(const Take& S)
{
    switch (S.Now)
    {
    case Phase::Greeting:case Phase::Inspect:return "ВИКИ";
    case Phase::Catch:case Phase::Spill:case Phase::Reply:return "УТЮГ";
    case Phase::Dispute:return "ПОСЕТИТЕЛЬ";
    case Phase::Address:return S.Choice==2 ? "ВИКИ":"ДАНК";
    default:return "";
    }
}
inline const char* Line(const Take& S)
{
    switch (S.Now)
    {
    case Phase::Greeting:
        if (S.Host) return S.Trusted ? "Папа про фонарь рассказал. А эту птицу я знаю.":"Ты от папы? Подсоби, я на кухне одна.";
        return S.News==3 ? "Два гудка… Я дала папе послушать вашу запись.":
            S.News==2 ? "По радио ты за друга вступился. А за меня?":"Я тебя в новостях видела. Чай? Руки трясутся.";
    case Phase::Inspect:
        return S.Selected!=S.Target ? "Это соседний стол. Сверь сумму.":"Оплачено. Сейчас я ему сдачу…";
    case Phase::Catch:return S.Hurt ? "Ух, кисть… Не задело тебя?":"Тихо, горячий же. Вики, ты цела?";
    case Phase::Spill:return "Вики, отойди. Я сам соберу.";
    case Phase::Dispute:return "Дважды пробила! Пусть выйдет сюда!";
    case Phase::Reply:
        return S.Choice==2 ? "Я сказал, от двери отошёл!":
            S.Choice==3 ? "Позови отца. Вики, где я видел это клеймо?":
            "Вот один чек. Друг мой ранен. Дай поговорить.";
    case Phase::Address:
        if (S.Choice==2) return "За дверью останься. Данк сказал, Билл в седьмом.";
        if (S.Clean() && S.Choice==3) return "Литейка. Билл там работал. Ключ у меня, пошли.";
        if (S.Clean()) return "Вики за тебя ручается. У Билла я знаю чёрный ход.";
        return S.Choice==3 ? "Клеймо с литейки. Спроси Билла в седьмом ФАПе.":
            "Вики написала на обороте, где найти Билла.";
    default:return "";
    }
}
}
