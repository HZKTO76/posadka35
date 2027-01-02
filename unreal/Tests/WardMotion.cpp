// g++ -std=c++20 -Os -s -pipe Tests/WardMotion.cpp -o /tmp/WardMotion && /tmp/WardMotion
// Без P35G используется нейтральная грудная клетка (Library::Sample).
// Двухзвенная IK, перевод в оси UE и веки — из постановки №21.
#include "../Source/Posadka35/PosadkaWard.h"
#include "../Source/Posadka35/PosadkaWardPose.h"
#include <cassert>
#include <cstdio>

using namespace PosadkaWard;
using PosadkaReunion::Gesture::Get;

int main()
{
    const PosadkaGait::Library Gait;
    const PosadkaRig::Model Rig;
    using Bones=std::array<float,27*12>;
    std::array<std::array<float,4>,61> Shared{};
    for (int Hz:{30,60,120}) for (bool Held:{false,true})
    {
        Rescue V;
        V.Begin();
        float Forward=0,Back=0,Close=0,Speed=0;
        PosadkaRig::Vec Last{};
        for (int I=1;I<=7*Hz;++I)
        {
            V.Advance(1./Hz,Held && I==4*Hz,Held && I>=4*Hz);
            const float T=float(V.T);
            Bones B{};
            const auto Blink=Pose(T,V.Caught,Gait,Rig,B.data());
            const auto C=Face(T,V.Caught);
            assert(C.Lids(Blink)>=0 && C.Lids(Blink)<=1 && C.Tension>=0 && C.Tension<=1 && std::abs(C.Brow)<=1);
            if (T<=5.f)
            {
                Bones Other{};
                assert(Pose(T,!V.Caught,Gait,Rig,Other.data())==Blink && B==Other && C==Face(T,!V.Caught));
            }
            if (T<5.f) continue;
            const auto Arm=Get(B.data(),5),Elbow=Get(B.data(),6),Hand=Get(B.data(),7);
            const auto S=Arm.Point({.1803f,1.383f,-.005f}),E=Elbow.Point({.1803f,1.093f,-.005f});
            const auto W=Hand.Point({.1803f,.838f,-.005f});
            assert(std::abs(std::sqrt((E+S*(-1)).Size2())-.29f)<.00001f);
            assert(std::abs(std::sqrt((W+E*(-1)).Size2())-.255f)<.00001f);
            // До правки продольная цель запястья всегда была 1,084 м при тазе на 0,94 м.
            const auto P=W.UE(1000);
            const float Lag=P.Y+144.f;
            if (I>5*Hz) Speed=std::max(Speed,Hz*std::sqrt((P+Last*(-1)).Size2()));
            Last=P;
            Forward=std::max(Forward,Lag);
            Back=std::max(Back,-Lag);
            Close=std::max(Close,Blink);
            if (Held || T>=5.65f) assert(std::abs(Lag)<.001f);
            if (!Held && I%(Hz/30)==0)
            {
                const auto K=(I-5*Hz)/(Hz/30);
                const std::array<float,4> Sample{P.Y,P.Z,C.Tension,Blink};
                if (Hz==30) Shared[K]=Sample;
                else assert(Sample==Shared[K]);
            }
            if (!Held && T>5.12f && T<5.18f) assert(C.Tension>.85f && Blink>.99f);
        }
        assert(V.Caught==Held && V.Review());
        assert(Close==1.f && Speed<200.f);
        if (Held) assert(Speed<24.f);
        else assert(std::abs(Forward-12.f)<.001f && std::abs(Back-5.76f)<.001f);
        std::printf("%d Hz %s: wrist mm +%.3f / -%.3f, peak mm/s %.2f, blink %.3f\n",
            Hz,Held ? "caught":"miss",Forward,Back,Speed,Close);
    }
}
