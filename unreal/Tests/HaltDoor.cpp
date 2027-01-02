// №79. Проверка движения от механики до размещения деталей, без движка.
// Из unreal/ запустить через Tests/HaltRescue.sh.
#include "PosadkaHaltBody.h"
#include "PosadkaHaltStage.h"
#include <cassert>
#include <cstdio>
#include <numbers>

namespace
{
namespace H=PosadkaHalt;
constexpr double Rad=std::numbers::pi/180.;

void Opening()
{
    const auto Leaf=H::Part({},H::DoorLeaf);
    assert(!Leaf.Vertices.empty());
    // Отдельно от проверки проходящего человека проверяем выступающие
    // детали при всех углах, включая крайние положения и обратный ход.
    double Side=100.,Bottom=100.,Top=100.;
    for (int I=0;I<=840;++I)
    {
        const double S=std::sin(I*.1*Rad),C=std::cos(I*.1*Rad);
        for (const auto& V:Leaf.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            const double L=99.+S*X+C*Y;
            Side=std::min({Side,L-4.,100.-L});
            Bottom=std::min(Bottom,double(Z));
            Top=std::min(Top,205.-Z);
        }
    }
    std::fprintf(stderr,"Leaf 0..84 deg, 841 samples, side %.3f cm, floor %.3f cm, top %.3f cm\n",Side,Bottom,Top);
    assert(Side>.1 && Bottom>.6 && Top>.95);
}

void Seated(const H::Take& V)
{
    assert(H::Turn(V,H::DoorLeaf)==0. && H::Turn(V,H::Lever)==90. && H::Pitch(V,H::Lever)==0.);
    const auto P=H::Place(V,H::Lever);
    assert(P.X==294. && P.Y==13. && P.Z==98.);
}

void Cycle(int Hz,int Pick)
{
    H::Take V;
    V.Done=true;
    V.Caught=true;
    V.Pick=Pick;
    V.Called=Pick==3;
    V.Cut(H::Phase::Source);
    V.Clock=14.;
    int Frames=0,Press=0,Wide=0,Cross=0;
    double Prev=0.,P0=0.,Rate=0.,Return=0.,Peak=0.,Down=0.,Pivot=0.;
    while (V.Now==H::Phase::Source || V.Now==H::Phase::Listen)
    {
        const double Angle=H::Turn(V,H::DoorLeaf),Lever=H::Pitch(V,H::Lever);
        const auto M=H::Where(V,false);
        if (Pick!=1) Seated(V);
        assert(H::Visible(V,H::DoorLeaf) && H::Visible(V,H::Lever));
        const auto Hinge=H::Place(V,H::DoorLeaf),A=H::Place(V,H::Lever);
        assert(Hinge.X==316. && Hinge.Y==99. && Hinge.Z==0.);
        // Конец квадратного стержня должен оставаться в розетке при
        // произвольной комбинации наклона ручки и поворота полотна.
        const double Turn=H::Turn(V,H::Lever)*Rad;
        const double Dx=A.X-Hinge.X+7.1*std::sin(Turn);
        const double Dy=A.Y-Hinge.Y-7.1*std::cos(Turn);
        const double C=std::cos(Angle*Rad),S=std::sin(Angle*Rad);
        Pivot=std::max(Pivot,std::hypot(Dx*C+Dy*S+14.9,Dy*C-Dx*S+86.));
        assert(A.Z==98. && Pivot<1.e-6);
        assert(Angle>=0 && Angle<=84. && Lever>=-16. && Lever<=0.);
        if (Lever<0.) ++Press;
        if (Angle>83.) ++Wide;
        if (M.X>=320.f)
        {
            assert(Angle>=82. && Lever==0.);
            ++Cross;
        }
        Rate=std::max(Rate,(Angle-Prev)*Hz);
        Return=std::max(Return,(Prev-Angle)*Hz);
        Down=std::min(Down,Lever);
        Peak=std::max(Peak,Angle);
        assert(std::abs(Lever-P0)*Hz<114.);
        if (Prev==0. && Angle>0.) assert(Lever<-15.8);
        if (Frames<11*Hz) assert(Angle>=Prev);
        else assert(Angle<=Prev);
        P0=Lever;
        Prev=Angle;
        ++Frames;
        V.Advance(1./Hz,0,false);
    }
    assert(V.Now==H::Phase::After && Frames==(Pick==1 ? 155:126)*Hz/10);
    if (Pick==1)
    {
        assert(Peak==84. && Down==-16. && Rate<125. && Return<94.);
        assert(Press>=Hz/2 && Wide>2*Hz && Cross>Hz);
    }
    else assert(!Press && !Wide && !Cross);
    Seated(V);
    V.Advance(12.,0,false);
    assert(V.Ready());
    V.Advance(1./Hz,0,false,true);
    Seated(V);
    if (Pick!=3)
    {
        assert(V.Now==H::Phase::Choice && V.Pick==0);
        V.Advance(1./Hz,3-Pick,false);
        assert(V.Now==H::Phase::Source && V.Pick==3-Pick);
        Seated(V);
    }
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.9f\n",
        Hz,Pick,Frames,Press,Wide,Cross,Down,Peak,Rate,Return,Pivot);
}
}
int main()
{
    Opening();
    std::puts("hz,pick,frames,lever_frames,wide_frames,outside_frames,min_pitch_deg,max_yaw_deg,open_deg_s,close_deg_s,shaft_error_cm");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) Cycle(Hz,Pick);
}
