// Два прохода киноплёнки из ДК. Временная разметка остаётся у проектора.
// Настоящую передачу управления и запись водителя выполняет вызывающий код.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaStory
{
struct Projector
{
    enum class Phase { Off,First,Pass,Second,Align,Found };
    Phase Step=Phase::Off;
    int Index=0,Pinned=-1,Mistakes=0;
    double Shift=0.,Lock=0.;
    bool Solved=false;

    // Кадры 2 и 6 из Tests/ProjectorFilm.py. На втором проходе вагон
    // сдвинут вправо, поэтому на экране вычитаем Shift из координаты X.
    static constexpr double Target=44.;
    bool Open() const { return Step!=Phase::Off; }
    bool SecondRole() const { return Step==Phase::Second || Step==Phase::Align || Step==Phase::Found; }
    bool Aligned() const { return std::abs(Shift-Target)<=3.+1.e-6; }

    void Start()
    {
        *this={};
        Step=Phase::First;
    }

    const char* Prompt() const
    {
        if (Refused) return "Ключ не передан. Ещё раз Tab или пропуск Backspace.";
        switch (Step)
        {
        case Phase::First: return "Царёв, косая вмятина и «72» в конце. Стрелки и E.";
        case Phase::Pass: return "Царёв, передай Утюгу ключ клавишей Tab. R меняет кадр.";
        case Phase::Second:
            if (Miss && Pinned!=2) return "Вагон другой. Tab вернёт Царёву первую катушку.";
            if (Miss) return "Сверь последние цифры и вмятину. Листай дальше.";
            return "Утюг, найди тот же вагон. Стрелки листают, E сверяет.";
        case Phase::Align:
            if (Lock>0.) return "Не отпускай E. Смотри на кромку двери.";
            if (Aligned()) return "Утюг, зафиксируй совпадение. Зажми E на полсекунды.";
            return Shift<Target ? "Сдвигай второй кадр влево до совпадения дверей."
                                : "Чуть правее. Совмести края вмятины.";
        case Phase::Found: return "Один вагон прошёл дважды. Нажми E, покажи Царёву.";
        default: return "";
        }
    }

    // Direction = -1 влево, +1 вправо. Листаем по нажатию, сдвигаем
    // наложение по удержанию. Только true завершает сравнение и запускает сцену.
    template<class GiveKey>
    bool Tick(double Dt,int Direction,bool LeftRightPressed,bool EPressed,bool EDown,
              bool Tab,bool Retry,bool Skip,GiveKey Pass)
    {
        if (!Open()) return false;
        if (Skip)
        {
            Step=Phase::Off;
            Solved=false;
            return true;
        }
        if (Retry)
        {
            Browse(SecondRole() ? 4:0);
            return false;
        }
        if (Tab && (Step==Phase::Pass || Step==Phase::Second))
        {
            if (Pass()) Browse(Step==Phase::Pass ? 4:Pinned);
            else Refused=true;
            return false;
        }
        Direction=std::clamp(Direction,-1,1);
        if (Step==Phase::First || Step==Phase::Second)
        {
            const int Base=Step==Phase::First ? 0:4;
            if (LeftRightPressed && Direction)
            {
                Index=Base+(Index-Base+4+Direction)%4;
                Miss=Refused=false;
            }
            else if (EPressed)
            {
                Refused=false;
                if (Step==Phase::First)
                {
                    Pinned=Index;
                    Step=Phase::Pass;
                }
                else if (Pinned==2 && Index==6)
                {
                    Step=Phase::Align;
                    Miss=false;
                }
                else
                {
                    ++Mistakes;
                    Miss=true;
                }
            }
        }
        else if (Step==Phase::Align)
        {
            if (!std::isfinite(Dt) || Dt<=0.) return false;
            const double Seconds=std::min(Dt,.1);
            Shift=std::clamp(Shift-Direction*Target*Seconds,-100.,100.);
            // Требуем новое нажатие в зоне допуска, в том числе после
            // ухода с метки при удерживаемой E. Старая команда выбора не годится.
            if (!EDown || !Aligned()) Lock=0.;
            else if (EPressed || Lock>0.)
            {
                Lock+=Seconds/.5;
                if (Lock>=1.-1.e-6)
                {
                    Lock=1.;
                    Step=Phase::Found;
                }
            }
        }
        else if (Step==Phase::Found && EPressed)
        {
            Step=Phase::Off;
            Solved=true;
            return true;
        }
        return false;
    }

private:
    bool Refused=false,Miss=false;
    void Browse(int FrameNumber)
    {
        Index=FrameNumber;
        if (Index<4) Pinned=-1;
        Step=Index<4 ? Phase::First:Phase::Second;
        Shift=Lock=0.;
        Refused=Miss=false;
    }
};
}
