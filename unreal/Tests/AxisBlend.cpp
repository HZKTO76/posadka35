// g++ -std=c++20 -O2 Tests/AxisBlend.cpp -o Saved/AxisBlend
#include "../Source/Posadka35/PosadkaReunionPose.h"
#include <cstdio>
#include <numbers>

namespace
{
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Vec;
using PosadkaReunion::Gesture::Cross;

// Независимая опора — вращение единичным кватернионом.
Axes Turn(Axes Start,Vec Axis,double Angle)
{
    const Vec Q=Axis*float(std::sin(.5*Angle));
    const auto Rotate=[&](Vec V)
    {
        return V+Cross(Q,V*float(std::cos(.5*Angle))+Cross(Q,V))*2.f;
    };
    return {Rotate(Start.X),Rotate(Start.Y),Rotate(Start.Z)};
}

float Delta(Axes A,Axes B)
{
    return std::sqrt(std::max({(A.X+B.X*(-1)).Size2(),(A.Y+B.Y*(-1)).Size2(),(A.Z+B.Z*(-1)).Size2()}));
}
}

int main()
{
    const Axes Rest=Axes::Read(PosadkaRig::Identity);
    constexpr double Pi=std::numbers::pi;
    bool Ok=true;
    std::puts("hz,samples,min_det,max_det,max_axis_error,max_step");
    for (int Hz:{30,60,120})
    {
        float Lo=1,Hi=1,Error=0,Step=0;
        int Count=0;
        for (Axes From:{Rest,Turn(Rest,Vec{3,2,-1}.Unit(),1.44)})
        for (Vec Direction:{Rest.X,Rest.Y,Rest.Z,Vec{1,2,3},Vec{-1,1,1},Vec{5,-7,-.43f}})
        for (double Angle:{0.,.04,-1.24,2.96,Pi-1.e-5,-Pi+1.e-5,Pi})
        {
            const auto Axis=Direction.Unit();
            const Axes To=Turn(From,Axis,Angle);
            // Для ровно 180° обе дуги кратчайшие, направление на всём пути одно.
            const Axes Half=To.BlendFrom(From,.5f);
            const bool Reverse=Angle==Pi && Delta(Half,Turn(From,Axis,-Pi*.5))<Delta(Half,Turn(From,Axis,Pi*.5));
            auto Last=From;
            for (int I=0;I<=Hz;++I)
            {
                const float W=float(I)/Hz;
                const auto A=To.BlendFrom(From,W);
                const auto D=Cross(A.X,A.Y).Dot(A.Z);
                if (!std::isfinite(D)) return 2;
                Lo=std::min(Lo,D);Hi=std::max(Hi,D);
                Error=std::max(Error,Delta(A,Turn(From,Axis,W*(Reverse ? -Angle:Angle))));
                Step=std::max(Step,Delta(Last,A));
                Last=A;
                ++Count;
            }
        }
        // При неподвижной оси ровно 180° смена ориентации всей исходной
        // позы не должна менять выбор дуги из-за округления sin(π).
        for (Vec Direction:{Rest.Z,Vec{1,2,3},Vec{-1,1,1}})
        {
            const auto Axis=Direction.Unit();
            Axes Last{};
            for (int I=0;I<=Hz;++I)
            {
                const auto From=Turn(Rest,Vec{2,-1,4}.Unit(),2.*I/Hz);
                const auto Half=Turn(From,Axis,Pi).BlendFrom(From,.5f);
                const float D=Cross(Half.X,Half.Y).Dot(Half.Z);
                if (!std::isfinite(D)) return 2;
                Lo=std::min(Lo,D);Hi=std::max(Hi,D);
                if (I) Step=std::max(Step,Delta(Last,Half));
                Last=Half;
                ++Count;
            }
        }
        std::printf("%d,%d,%.8f,%.8f,%.8f,%.8f\n",Hz,Count,Lo,Hi,Error,Step);
        Ok=Ok && Lo>.99999f && Hi<1.00001f && Error<.00001f && Step<=2.*std::sin(Pi/(2*Hz))+.00001;
    }
    return Ok ? 0:1;
}
