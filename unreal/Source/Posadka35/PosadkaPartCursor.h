// Связываем навигацию по машине с каталогом деталей, не меняя установленное и примеряемое.
#pragma once

#include "PosadkaRail.h"
#include "PosadkaStyle.h"

namespace PosadkaRail
{
struct Cursor
{
    int Index = Home, Section = -1, Axle = -1;
    bool Flip = false;
    // Положение указателя независимо от кнопок. Оно не влияет на попадания курсора мыши.
    double X = 0, Y = 0, Angle = 0;
    double FromX = 0, FromY = 0, FromAngle = 0, Elapsed = 0;
    bool Started = false, ShowLabel = false;
    int Selected = -1;

    bool Active() const { return Index != Home; }
    void Release() { *this = {}; }

    View ViewFor(const PosadkaStyle::Catalog& C) const
    {
        if (Index==Kit && C.Find(PosadkaNiva::Id))
        {
            auto V=C.Find(PosadkaNiva::Id)->Options.front().Pose;
            if (Flip) V.Yaw=-V.Yaw;
            return V;
        }
        if (C.SamaraBody() && Axle<0)
        {
            auto V=C.Slots[Section].Options.front().Pose;
            if (Flip) V.Yaw=-V.Yaw;
            return V;
        }
        if (C.CompactBody && Axle<0)
        {
            const double Rear=Flip ? PosadkaOrbit::Pi : -PosadkaOrbit::Pi;
            if (Index==Kit) return {0,.089,4.98,{0,.76,0},.74};
            if (Index==Headlight) return {Flip ? .48 : -.48,.099,4.22,{0,.71,.29},.71};
            if (Index==Skirt) return {Flip ? 1.57 : -1.57,.075,5.45,{0,.71,0},.73};
            if (Index==Bumper) return {0,.018,4.045,{0,.613,0},.69};
            if (Index==RearBumper) return {Rear,.042,4.79,{0,.57,0},.69};
            if (Index==Spoiler) return {Rear,.222,4.96,{0,.75,0},.74};
        }
        View V=Plan(Index,Flip);
        if (Axle>=0)
        {
            const auto P=C.WheelCenters[Axle];
            V.T.X=(std::abs(P.Y)+C.Lateral(1+2*Axle,false)+C.Ride.Track(Axle!=0))/100-.10;
            V.T.Z=P.X/100+(Axle ? .20 : -.20);
        }
        if (Index==Exhaust && C.Installed.at("exhaust")==4)
            V={Flip ? 1.99 : -1.99,.06,3.6,{.46,.44,-.82}};
        return V;
    }

    bool Focus(const PosadkaStyle::Catalog& C, int Number, bool OtherSide)
    {
        if (Number<=Home || Number>=Count) return false;
        const int End=Number==FrontRim ? 0 : Number==RearRim ? 1 : -1;
        // В боковой точке M150 выбираем плёнку на дверях.
        const int Slot=Number==Kit && C.HasBodyKit() ? C.BodyKitSection() :
            Number==Hood && C.PairedHeadlights() ? C.SectionOf("headlights") :
            C.SectionOf(End>=0 ? "rims" : C.SamaraBody() && Number==Headlight ? "grille" :
                        C.CompactBody && Number==Skirt ? "vinyl" : Stops[Number].Id);
        if (Slot<0 || (Number==Index && Flip==OtherSide)) return false;
        Index=Number;
        Section=Slot;
        Axle=End;
        Flip=OtherSide;
        FromX=X;
        FromY=Y;
        FromAngle=Angle;
        Elapsed=0;
        Selected=-1;
        ShowLabel=false;
        return true;
    }

    bool At(const PosadkaStyle::Catalog& C, const PosadkaPins::Mark& M, bool OtherSide)
    {
        if (M.Section<0 || M.Section>=int(C.Slots.size())) return false;
        if (M.Axle>=0) return Focus(C,M.Axle ? RearRim : FrontRim,OtherSide);
        if (C.Slots[M.Section].Id==PosadkaNiva::Id) return Focus(C,Kit,OtherSide);
        if (C.SamaraBody() && C.Slots[M.Section].Id=="grille") return Focus(C,Headlight,OtherSide);
        if (C.Slots[M.Section].Id=="headlights") return Focus(C,Hood,OtherSide);
        if (C.CompactBody && C.Slots[M.Section].Id=="vinyl") return Focus(C,Skirt,OtherSide);
        for (int I=1; I<Count; ++I)
            if (C.Slots[M.Section].Id==Stops[I].Id) return Focus(C,I,OtherSide);
        return false;
    }

    bool Step(const PosadkaStyle::Catalog& C, int Direction, bool CameraSide=false)
    {
        if (Direction<0 || Direction>=4) return false;
        if (C.SamaraBody())
        {
            // В верхней точке между фарами выбираем саму решётку.
            if (!Active()) return Focus(C,Kit,CameraSide);
            // Парные фары выбираем между комплектом и решёткой.
            if (C.PairedHeadlights())
            {
                if ((Direction==3 && Index==Kit) || (Direction==2 && Index==Headlight)) return Focus(C,Hood,Flip);
                if (Direction==3 && Index==Hood) return Focus(C,Headlight,Flip);
            }
            if (C.SedanSpoiler())
            {
                if (Direction==2 && Index==RearBumper) return Focus(C,Spoiler,Flip);
                if (Direction==3 && Index==Spoiler) return Focus(C,RearBumper,Flip);
            }
            if (Direction==2) return Focus(C,Index==Bumper ? Headlight : Kit,Flip);
            if (Direction==3) return Focus(C,Index==Kit ? Headlight : Index==RearRim ? RearBumper : Bumper,Flip);
            const bool Front=(Direction==1)!=Flip;
            if (Index==Kit) return Focus(C,Front ? Bumper : RearBumper,Flip);
            if (Index==FrontRim) return Focus(C,Front ? Bumper : RearRim,Flip);
            if (Index==RearRim) return Focus(C,Front ? FrontRim : RearBumper,Flip);
            const bool Back=Index==RearBumper || Index==Spoiler;
            return Focus(C,Back ? RearRim : FrontRim,Direction==int(!Back));
        }
        if (C.CompactBody)
        {
            if (!Active()) return Focus(C,Kit,CameraSide);
            const bool Rear=Index==RearRim || Index==RearBumper || Index==Spoiler;
            if (Direction>=2)
            {
                if (Rear) return Focus(C,Direction==2 ? Spoiler : RearBumper,Flip);
                if (Index==Kit || Index==Bumper) return Focus(C,Headlight,Flip);
                return Focus(C,Direction==2 ? Kit : Bumper,Flip);
            }
            const bool ToFront=(Direction==1)!=Flip;
            if (Index==Skirt) return Focus(C,ToFront ? FrontRim : RearRim,Flip);
            if (Index==Headlight) return Focus(C,ToFront ? Bumper : FrontRim,Flip);
            if (Axle<0) return Focus(C,Rear ? RearRim : FrontRim,Direction==int(!Rear));
            return Focus(C,Rear ? (ToFront ? Skirt : RearBumper) :
                                  (ToFront ? Bumper : Skirt),Flip);
        }
        if (C.Find(PosadkaNiva::Id))
        {
            if (!Active()) return Focus(C,Kit,CameraSide);
            if (Direction==2) return Focus(C,Kit,Flip);
            if (Direction==3) return Focus(C,FrontRim,Flip);
        }
        // На машинах без кузовного каталога ходим по четырём ступицам.
        // Порядок сохраняет экранное направление при переходе через нос и корму.
        if (!C.Find("hood") && C.Find("rims"))
        {
            const bool Side=Active() ? Flip : CameraSide;
            if (Direction>=2) return Focus(C,Direction==2 ? FrontRim : RearRim,Side);
            const bool Rear=(Direction==0)!=Side;
            const bool Cross=Axle>=0 && (Axle==1)==Rear;
            return Focus(C,Rear ? RearRim : FrontRim,Side!=Cross);
        }
        bool OtherSide=Flip;
        // При пересечении оси продолжаем обход на противоположном борту.
        if (Direction<2 && Index!=Home)
        {
            const double Yaw=Stops[Index].Plan.Yaw;
            if (Yaw==0) OtherSide=Direction==1;
            else if (Yaw==-PosadkaOrbit::Pi) OtherSide=Direction==0;
            if (OtherSide) Direction=1-Direction;
        }
        return Focus(C,Stops[Index].Next[Direction],OtherSide);
    }

    void Animate(const std::vector<PosadkaPins::Mark>& Marks, double Seconds, const PosadkaOrbit::Camera& Rig,
                 double TravelTime=.28)
    {
        Selected=-1;
        ShowLabel=false;
        if (!Active()) return;
        Elapsed+=std::max(0.,Seconds);
        for (int I=0; I<int(Marks.size()); ++I)
        {
            const auto& M=Marks[I];
            if (M.Section!=Section || M.Axle!=Axle) continue;
            Selected=I;
            // При общей камере (рамка и фон номера) движение указателя занимает 0,28 с.
            const double T=std::min(Rig.Progress(),Elapsed/TravelTime);
            if (!Started) { FromX=M.X; FromY=M.Y; Started=true; }
            ShowLabel=T>=.84;
            const double U=std::clamp(T/.86,0.,1.);
            const double K=U*U*(3-2*U);
            X=FromX+(M.X-FromX)*K;
            Y=FromY+(M.Y-FromY)*K;
            Angle=FromAngle+4*PosadkaOrbit::Pi/11*K;
            if (T>=1) { FromX=X; FromY=Y; }
            break;
        }
    }
};
}
