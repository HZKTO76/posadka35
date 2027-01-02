// №87. Стык 858/859 с настоящим резервом звука, конец салюта и повтор.
#include "PosadkaRoccoStage.h"
#include "PosadkaPlayout.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace X=PosadkaRocco;
using P=X::Phase;
using D=X::Dog::Transform;
using Point=PosadkaFirst::Point;

double Gap(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}

struct Sample
{
    D Head,Body;
    PosadkaFirst::Shot Shot;
    double Focus,Brow;
    explicit Sample(const X::Take& V):
        Head(X::Motion<D>(V,X::DogBase+X::Dog::Head)),
        Body(X::Motion<D>(V,X::DogBase+X::Dog::Body)),
        Shot(X::Camera(V)),Focus(X::Path(V).Focus),Brow(X::Face(V,true).Brow) {}
};

struct Stats
{
    double Clock=0.,Camera=0.,Yaw=0.,Rate=0.,After=0.,Retry=0.,Body=0.,Reset=0.,Focus=0.,Brow=0.;
    int Runs=0;
    void Run(int Hz,int Pick,int Wait,int Trial)
    {
        X::Take V;
        V.Pick=Pick;V.Signal=7;V.Cut(P::Source);
        V.Clock=14.+Wait*.3;
        PosadkaPlayout::Tail Tail;
        Tail.Arm(9.);
        const float Dt=1.f/Hz;
        bool Cross=false,End=false;
        for (int I=0;I<16*Hz;++I)
        {
            const P Was=V.Now;
            const double Old=V.Clock;
            const Sample A(V);
            const float Step=Tail.Step(V.T,Dt);
            const bool Call=V.Window() && Trial && (!V.Again() || Trial==2);
            const bool Repeat=Was==P::Listen && Trial==3 && V.Failed() && V.T>5.1 && !V.Retried;
#ifdef P35_BEFORE_ROCCO
            V.Advance(Step,0,Call,Repeat);
#else
            V.Playout(Dt,Step,0,Call,Repeat);
#endif
            Clock=std::max(Clock,std::abs((V.Clock-Old)-Dt));
            if (Was==P::Source && V.T<7. && Was==V.Now) continue;
            const Sample B(V);
            const double Angle=std::abs(A.Head.Yaw-B.Head.Yaw);
            Brow=std::max(Brow,std::abs(B.Brow-A.Brow));
            if (Was==P::Source)
            {
                Rate=std::max(Rate,Angle*Hz);
                if (V.Now==P::Listen)
                {
                    Camera=std::max(Camera,Gap(A.Shot.Eye,B.Shot.Eye));
                    Yaw=std::max(Yaw,Angle);
                    Cross=true;
                    assert(!Tail.End && V.T==0.);
                }
            }
            if (Was==P::Listen && (V.Now==P::After || Repeat))
            {
                Focus=std::max(Focus,std::abs(B.Focus-A.Focus));
                Body=std::max(Body,Gap(A.Body.At,B.Body.At));
                if (Repeat)
                {
                    Reset=std::max(Reset,Gap(A.Body.At,B.Body.At));
                    Retry=std::max(Retry,Angle);
                    assert(V.Retried && V.T==0.);
                }
                else
                {
                    After=std::max(After,Angle);
                    assert(V.Matched==(Trial==2 || (Trial==1 && Pick!=3)));
                }
                End=true;break;
            }
        }
        assert(Cross && End);
        ++Runs;
    }
};
#ifndef P35_BEFORE_ROCCO
// Игрок может повторить неудачный двойной свисток и во время залпа,
// и уже на выходе из приседа. Перебираем каждый доступный кадр повтора.
static void Retries(int Hz)
{
    for (bool First:{false,true})
    {
        X::Take V;V.Signal=7;V.Pick=3;V.Cut(P::Listen);
        for (int I=0;I<Hz*6;++I)
        {
            if (V.Failed())
            {
                auto W=V;
                const Sample A(V);
                W.Advance(1./Hz,0,false,true);
                const Sample B(W);
                assert(W.Retried && W.Hit<0. && !W.Matched && W.T==0.);
                assert(Gap(A.Body.At,B.Body.At)*Hz<.44);
                assert(std::abs(A.Head.Yaw-B.Head.Yaw)*Hz<2.7);
                assert(std::abs(A.Focus-B.Focus)<1.e-6 && std::abs(A.Brow-B.Brow)<1.e-6);
                // При повторе с общего 860 идёт монтажная склейка на собаку.
                assert(B.Shot.Cut==859 && (A.Shot.Cut==860 || A.Shot.Cut==861));
                if (A.Shot.Cut==861)
                    assert(Gap(A.Shot.Eye,B.Shot.Eye)<.001 && Gap(A.Shot.Target,B.Shot.Target)<.001);
            }
            V.Advance(1./Hz,0,First && I==26*Hz/10);
        }
    }
}
#endif
}

int main()
{
    std::puts("hz,runs,clock_error_ms,camera_cm,yaw_deg,turn_deg_s,after_deg,retry_deg,body_cm,retry_body_cm,focus,brow_delta");
    for (int Hz:{30,60,120})
    {
        Stats S;
        for (int W=0;W<25;++W) for (int I:{1,2,3}) for (int J:{0,1,2,3})
            if (J!=3 || I==3) S.Run(Hz,I,W,J);
        std::printf("%d,%d,%.6f,%.7f,%.5f,%.4f,%.5f,%.5f,%.6f,%.6f,%.5f,%.5f\n",
            Hz,S.Runs,1000.*S.Clock,S.Camera,S.Yaw,S.Rate,S.After,S.Retry,S.Body,S.Reset,S.Focus,S.Brow);
        std::fflush(stdout);
#ifndef P35_BEFORE_ROCCO
        Retries(Hz);
        assert(S.Clock<1.e-7 && S.Camera<.01 && S.Yaw*Hz<6. && S.Rate<54.);
        assert(S.After*Hz<10. && S.Retry*Hz<10. && S.Reset*Hz<.44 && S.Focus<.001);
        // При возврате после салюта скорость груди включает отпускание
        // приседа (6,25 см × 0,78 × 1,5 / 1,23 с) и само дыхание.
        assert(S.Body*Hz<6.5 && S.Brow*Hz<5.);
#endif
    }
}
