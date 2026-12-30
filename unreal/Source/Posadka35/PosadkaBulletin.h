// №25. Запись в новостях и запись из автобуса. Окно метки относится
// к показаниям камеры. Сдвигается только контрольная копия звука.
#pragma once
#include "PosadkaChapters.h"

namespace PosadkaBulletin
{
enum class Phase { Closed,Lead,Faces,Reaction,Replay,Desk,Align,Reject,Proof,Answer,Review };
struct Command
{
    int Pick=0,Shift=0;
    bool Act=false,Listen=false;
};
struct Take
{
    Phase Now=Phase::Closed;
    bool Bus=false,Witness=false,Mark=false,Matched=false,Knows=false;
    int Offset=0,Choice=0,Misses=0,Replays=0;
    double T=0.,Clock=0.,Spare=0.;
    static constexpr double Shot=.56,Arrival=.96,Horn=1.2,Other=1.49,Sample=.08;
    bool Active() const {return Now!=Phase::Closed;}
    bool Ready() const {return Now==Phase::Review && Choice!=0;}
    bool CanMix() const {return Matched && Bus && Witness;}
    bool InWindow() const {return Now==Phase::Replay && T>=Arrival-.21-1.e-6 && T<Arrival+.24-1.e-6;}
    void Cut(Phase Next){Now=Next;T=0.;}
    void Begin(const PosadkaChapters::Reading& Book)
    {
        *this={};
        if (Book.Page!=25) return;
        Bus=Book.DriverWitness();
        Witness=Book.Extra(5);
        Knows=Book.Choice[24]!=2;
        // У разных копий разное начало. При повторе из той же истории оно одинаковое.
        Offset=Bus ? (Book.Extra(15) ? -4:Book.First(21) ? 3:5):0;
        Cut(Phase::Lead);
    }
    void Input(Command C)
    {
        if (Now==Phase::Desk)
        {
            if (C.Pick==1 || C.Pick==2 || (C.Pick==3 && CanMix()))
            {
                Choice=C.Pick;
                Cut(Phase::Answer);
            }
            else if (C.Act)
            {
                if (!Bus) {Cut(Phase::Lead);return;}
                if (Matched) {Cut(Phase::Proof);return;}
                if (Mark) {Cut(Phase::Align);return;}
                ++Replays;
                Cut(Phase::Replay);
            }
        }
        else if (Now==Phase::Replay && C.Act && !Mark) Mark=InWindow();
        else if (Now==Phase::Align)
        {
            if (C.Shift)
            {
                Offset=std::clamp(Offset+std::clamp(C.Shift,-1,1),-6,6);
                T=0.;
            }
            else if (C.Listen) T=0.;
            else if (C.Act)
            {
                Matched=Offset==0;
                if (!Matched) ++Misses;
                Cut(Matched ? Phase::Proof:Phase::Reject);
            }
        }
    }
    void Advance(double Dt,Command C)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        Input(C);
        Spare+=std::min(Dt,.1);
        constexpr double Tick=1./120.;
        while (Spare>=Tick-1.e-9)
        {
            Spare-=Tick;
            Clock+=Tick;
            T+=Tick;
            switch (Now)
            {
            case Phase::Lead: if (T>=3.-1.e-7) Cut(Phase::Faces);break;
            case Phase::Faces: if (T>=2.4-1.e-7) Cut(Phase::Reaction);break;
            case Phase::Reaction: if (T>=2.8-1.e-7) Cut(Phase::Desk);break;
            case Phase::Replay: if (T>=2.4-1.e-7) Cut(Mark ? Phase::Align:Phase::Desk);break;
            case Phase::Reject: if (T>=1.25-1.e-7) Cut(Phase::Desk);break;
            case Phase::Proof: if (T>=2.65-1.e-7) Cut(Phase::Desk);break;
            case Phase::Answer: if (T>=3.15-1.e-7) Cut(Phase::Review);break;
            default:break;
            }
        }
    }
};
inline const char* Line(const Take& N)
{
    if (N.Now==Phase::Reaction)
    {
        if (!N.Knows) return "И как я теперь скажу ему про сумку?";
        return N.Bus ? "Стой. Это ж гудок нашего автобуса.":"Брат, тебя уже по всем каналам.";
    }
    if (N.Now==Phase::Answer)
    {
        if (N.Choice==3) return "Голос сниму. Оставлю выстрел и гудки.";
        if (N.Choice==2) return "Вы Вите дали слово. Теперь дайте мне.";
        return N.Matched ? "Илья, сравни. Четыре десятых до машины.":"Илья, сохрани эфир. Его могут подменить.";
    }
    return "";
}
}
