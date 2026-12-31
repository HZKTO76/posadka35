// Непрерывный ход Читырки между реальными нажатиями. Соперник, ступицы
// и диски остаются на земле. Показ не меняет тюнинг машины игрока.
#include "MeetReview.h"
#include "PosadkaMeetProps.h"
#include <limits>
#include <cassert>
#include <cstdio>

namespace
{
namespace X=PosadkaMeet;
using P=X::Phase;
using X::Take;

void Check(const Take& V)
{
    assert(std::isfinite(V.Speed) && V.Drop>=0. && V.Drop<=55.);
    assert(V.Target>=0 && V.Target<=55 && V.Target%5==0);
    const Take Rest{};
    const auto Body=X::Car(V,0);
    assert(std::abs(Body.Z-.4+.1*V.Drop)<1.e-5);
    assert(std::abs(X::Place(V,X::Finger).Z-Body.Z-X::Lip+.4)<1.e-5);
    for (int J=1;J<PosadkaSpot::PartCount;++J)
    {
        const auto A=X::Car(V,J),B=X::Car(Rest,J);
        assert(A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Yaw==B.Yaw);
    }
}

void Trace(int Hz)
{
    Take V;
    const auto Book=MeetReview::Book(2);
    V.Begin(Book,X::Order{true});
    const double Dt=1./Hz;
    assert(V.Now==P::Dial && !V.Window());
    for (double Bad:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        V.Advance(Bad,1,false);
    assert(!V.Clock && !V.Target && !V.Drop);
    // Набор до упора, два обратных импульса до остановки и замер на 45 мм.
    for (int Tick=1;Tick<=Hz*4;++Tick)
    {
        const int T=Tick*(120/Hz);
        const int Key=T<=144 && T%12==0 ? 1:T==156 || T==168 ? 2:0;
        const double Before=V.Drop,OldSpeed=V.Speed;
        V.Advance(Dt,Key,T==480);
        Check(V);
        assert(std::abs(V.Drop-Before)<64.*Dt);
        if (T==12) assert(V.Drop==0. && V.Speed==0. && V.Target==5);
        if (T==144) assert(V.Target==55 && V.Speed>0.);
        if (T==156) assert(V.Target==50 && V.Drop>Before && V.Speed>0. && V.Speed<OldSpeed);
        if (T==168) assert(V.Target==45 && !V.Window());
        if (T%12==0)
            std::printf("%d,%d,%d,%.7f,%.7f,%.6f,%.6f,%d\n",Hz,T,V.Target,V.Drop,V.Speed,
                X::Car(V,0).Z,X::Contact(V),int(V.Window()));
    }
    assert(V.Now==P::Mark && V.Measured && V.Height==45 && !V.Assist && V.Progress().Valid(Book));
    Take Loaded;
    Loaded.Begin(Book,V.Progress());
    assert(Loaded.Now==P::Mark && Loaded.Drop==45. && !Loaded.Speed && Loaded.Window());
    Check(Loaded);
}
}

int main()
{
    std::puts("hz,tick120,target_mm,drop_mm,speed_mm_s,body_cm,marker_cm,eligible");
    for (int Hz:{30,60,120}) Trace(Hz);
    Take V;V.Target=45;V.Drop=44.59;assert(!V.Window());
    V.Drop=44.61;V.Speed=-2.;assert(!V.Window());
    V.Speed=1.99;assert(V.Window());
    V.Target=50;V.Drop=50.;assert(V.Window());
    V.Drop=V.Target=55;assert(!V.Window());
}
