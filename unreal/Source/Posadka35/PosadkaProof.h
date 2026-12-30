// «Второй круг». Положение обоих людей относительно припаркованной
// Читырки в сантиметрах UE. Проба кадра живёт только до посадки.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
inline constexpr double PlateCentreX=-194.;
struct Mark
{
    double X=0.,Y=0.,Z=0.;
    // Центр капсулы, а не ступни. С любой стороны можно встать так,
    // чтобы остаться в зоне посадки и не закрывать среднюю часть номера.
    int Lamp() const
    {
        if (!(X>=-306. && X<=-249. && std::abs(Y)>=65. && std::abs(Y)<=118. &&
              std::abs(Z-89.)<=40.)) return 0;
        return Y>0. ? 1:-1;
    }
};

struct Sighting
{
    Mark Driver,Camera;
    double Aim=-1.; // косинус угла между взглядом и направлением на номер
    bool Clear=false,Still=false,FirstPerson=false,Following=false,Down=false;

    // Ожидающая капсула может игнорировать ECC_Visibility. Отсекаем
    // перекрытие номера телом и в этом случае (33 см и 3 см запаса).
    bool Shaded() const
    {
        const double X=Camera.X-PlateCentreX,Y=Camera.Y;
        const double D=Driver.X-PlateCentreX;
        const double Length2=X*X+Y*Y;
        if (!(Length2>0.)) return true;
        const double T=std::clamp((D*X+Driver.Y*Y)/Length2,0.,1.);
        const double DX=D-T*X,DY=Driver.Y-T*Y;
        return DX*DX+DY*DY<36.*36.;
    }
};

enum class Instruction
{
    None,FindDriver,StandByLamp,SetMark,Change,MoveBack,MoveIn,MoveAcross,
    Wait,UseEyes,Blocked,Aim,Release,Expose,Print
};

class Proof
{
    int Side=0;
    bool Pressed=false;
    double Held=0.,Age=0.;
    static constexpr double Duration=.7;
    Instruction Cue=Instruction::None;
    double Range=0.;
    Hero Photographer=Hero::Tsarev;

    Instruction Guide(const Campaign& C,const Sighting& S) const
    {
        using enum Instruction;
        if (!Side)
        {
            if (C.Lead!=C.StationDriver) return FindDriver;
            if (!S.Driver.Lamp()) return StandByLamp;
            if (!S.Still) return Wait;
            return Pressed && S.Down ? Release:SetMark;
        }
        if (C.Lead==C.StationDriver) return Change;
        if (!(Range>=250.)) return MoveBack;
        if (Range>600.) return MoveIn;
        if (!(std::abs(S.Camera.Y)<=Range*.34 && std::abs(S.Camera.Z-89.)<=55.)) return MoveAcross;
        if (!S.FirstPerson) return UseEyes;
        if (!S.Still) return Wait;
        if (!S.Clear || S.Shaded()) return Blocked;
        // Около двух градусов от оси. Из пяти метров ошибка до 17 см.
        if (!(S.Aim>=AimLimit && S.Aim<=1.000001)) return Aim;
        return Pressed && S.Down && Held==0. ? Release:Expose;
    }

public:
    static constexpr double PlateX=PlateCentreX,PlateZ=70.,AimLimit=.999390827;
    Hero Author() const { return Photographer; }
    Instruction Next() const { return Cue; }
    double Progress() const { return std::clamp(Held/Duration,0.,1.); }
    double Distance() const { return Range*.01; }
    double SincePrint() const { return Age; }
    bool Marked() const { return Side!=0; }
    bool Finder() const
    {
        return Cue==Instruction::Aim || Cue==Instruction::Expose ||
            (Cue==Instruction::Release && Side) || Cue==Instruction::Blocked;
    }
    void Cancel(bool Down=false) { *this={}; Pressed=Down; }

    // Водитель отмечает масштаб. Его реальный актор остаётся у фонаря
    // после Tab. Одного переключения или удержания E заранее недостаточно.
    bool Tick(Campaign& C,const Sighting& S,double Dt)
    {
        using enum Instruction;
        if (C.Mode!=Phase::Travel || !std::isfinite(Dt) || Dt<=0.)
        {
            Cancel(S.Down);
            return false;
        }
        if (Cue==Print && C.Place==Stop::Station && C.SecondPass)
        {
            Age+=std::min(.1,Dt);
            if (Age+1.e-6>=7.) Cancel(S.Down);
            return false;
        }
        if (C.Place!=Stop::Paint) { Cancel(S.Down); return false; }
        if (Side && (S.Driver.Lamp()!=Side || (C.Lead!=C.StationDriver && S.Following)))
            Cancel(S.Down);
        Range=std::isfinite(S.Camera.X) ? PlateX-S.Camera.X:0.;
        Cue=Guide(C,S);
        if (Cue==SetMark && S.Down && !Pressed)
        {
            Side=S.Driver.Lamp();
            Cue=Change;
        }
        Pressed=S.Down;
        if (Cue!=Expose || !S.Down) { Held=0.; return false; }
        Held+=std::min(.1,Dt);
        if (Held+1.e-6<Duration || !C.Retake()) return false;
        Cancel(S.Down);
        Photographer=C.Lead;
        Cue=Print;
        return true;
    }
};
}
