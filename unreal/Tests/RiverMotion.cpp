// g++ -std=c++20 -O1 -pipe Tests/RiverMotion.cpp -o /tmp/RiverMotion && /tmp/RiverMotion
#include "../Source/Posadka35/PosadkaRiver.h"
#include <cassert>
#include <cstdio>
#include <numbers>
#include <string_view>

using namespace PosadkaRiver;

// Исходное движение до введения торможения при захвате.
static double Previous(double T,double Catch)
{
    return 22.*Visit::Ease((T-1.)/1.95)*(Catch<0. ? 1.:1.-Visit::Ease((T-Catch)/.63));
}

static void Locker(int Hz)
{
    Visit V;
    V.Start(Beat::Locker);
    double Kicks[2]{};
    for (int I=0;I<=4*Hz;++I)
    {
        V.T=double(I)/Hz;
        if (I==3*Hz) assert(!V.Knock(V.T));
        if (I==33*Hz/10) assert(V.Knock(V.T));
        const double Before=Visit::Ease((V.T-.12)/.82),After=V.Door(16);
        assert(After>=0. && After<=Before);
        if (V.Count) Kicks[V.Count-1]=std::max(Kicks[V.Count-1],98.*(Before-After));
        if (V.T<3. || V.T>3.61) assert(After==Before);
    }
    for (double D:Kicks) assert(D>1.2 && D<1.9);
    std::printf("%d Hz door movement (deg) 0 -> %.3f, 0 -> %.3f\n",Hz,Kicks[0],Kicks[1]);
    V.Start(Beat::Locker);
    V.T=3.05;
    assert(!V.Count && V.Door(16)==1.);
    // Самый короткий допустимый интервал не обрывает хвост первого стука.
    assert(!V.Knock(3.05));
    V.T+=.16;
    const double Tail=V.Door(16);
    assert(Tail<1. && V.Knock(V.T) && V.Door(16)==Tail);
    V.Start(Beat::Locker);
    V.T=3.;
    assert(!V.Knock(V.T));
    V.T+=.08;
    const double Early=V.Door(16);
    assert(!V.Knock(V.T) && V.Count==1 && V.Door(16)==Early);
}

static void Ramp(int Hz,double Catch)
{
    Visit V;
    V.Start(Beat::Ramp);
    if (Catch>0.)
    {
        V.T=Catch;
        const double At=V.Tilt(),Delta=1.e-6;
        V.FirstTap=Catch;
        V.Moving=true;
        assert(At==V.Tilt());
        V.T=Catch-Delta;
        const double Speed=(At-V.Tilt())/Delta;
        V.T=Catch+Delta;
        assert(std::abs((V.Tilt()-At)/Delta-Speed)<.001);
    }
    double Peak[2]{},Fastest[2]{},Last[2]{},Rebound=0.;
    bool Raised=false;
    for (int I=0;I<=38*Hz/10;++I)
    {
        V.T=double(I)/Hz;
        const double Angle[]={Previous(V.T,Catch),V.Tilt()};
        if (Catch<0. || V.T<=Catch) assert(Angle[0]==Angle[1]);
        assert(Angle[1]>=0. && Angle[1]<=22.);
        for (int K=0;K<2;++K)
        {
            // Центр последней доски находится в 196 см от оси.
            const double Dip=196.*std::sin(Angle[K]*std::numbers::pi/180.);
            Peak[K]=std::max(Peak[K],Dip);
            Fastest[K]=std::max(Fastest[K],(Last[K]-Dip)*Hz);
            Last[K]=Dip;
        }
        // Упора достигаем между кадрами. Ищем первое касание с допуском 2 мм.
        if (Catch>0. && V.T>Catch+.14 && Last[1]<.2) Raised=true;
        if (Raised) Rebound=std::max(Rebound,Last[1]);
    }
    assert(V.Tilt()==(Catch<0. ? 22.:0.));
    if (Catch>0.) assert(Raised && Rebound>.3 && Rebound<1.8);
    if (Catch>=1.9) assert(Fastest[1]<Fastest[0]);
    std::printf("%d Hz catch %.2f s, drop cm %.2f -> %.2f, max lift cm/s %.2f -> %.2f, rebound cm %.2f\n",
        Hz,Catch,Peak[0],Peak[1],Fastest[0],Fastest[1],Rebound);
    const double End=V.Tilt();
    V.Finish(Catch<0. ? 2:1);
    assert(V.Tilt()==End);
    V.Start(Beat::Ramp);
    assert(!V.Moving && V.FirstTap<0. && !V.Tilt());
}

static void Trace()
{
    Visit Hatch,Bridge;
    Hatch.Start(Beat::Locker);
    Bridge.Start(Beat::Ramp);
    Bridge.Moving=true;
    Bridge.FirstTap=2.30;
    std::puts("t_s,old_drop_cm,new_drop_cm,knock_deg");
    for (int I=0;I<=228;++I)
    {
        const double T=I/60.;
        Bridge.T=Hatch.T=T;
        if (I==180 || I==198) Hatch.Knock(T);
        const auto Drop=[](double Angle){return 196.*std::sin(Angle*std::numbers::pi/180.);};
        std::printf("%.6f,%.4f,%.4f,%.4f\n",T,Drop(Previous(T,Bridge.FirstTap)),Drop(Bridge.Tilt()),
            98.*(Visit::Ease((T-.12)/.82)-Hatch.Door(16)));
    }
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--trace") {Trace();return 0;}
    if (argc!=1) return 2;
    for (int Hz:{30,60,120})
    {
        Locker(Hz);
        for (double Catch:{-1.,1.,1.9,2.3}) Ramp(Hz,Catch);
        // Самое длинное окно длится 1,32 с. Последний кадр ещё принимается.
        for (int Hit=Hz;Hit<=int(std::ceil(2.32*Hz));++Hit)
        {
            Visit V;
            V.Start(Beat::Ramp);
            V.FirstTap=double(Hit)/Hz;
            V.Moving=true;
            for (int I=Hit;I<=38*Hz/10;++I)
            {
                V.T=double(I)/Hz;
                const double Pitch=V.Tilt()*std::numbers::pi/180.;
                // Ось на 96 см. Нижняя точка балки X=-201, Z=-7 см.
                assert(Pitch>=0. && 96.-201.*std::sin(Pitch)-7.*std::cos(Pitch)>14.);
            }
            assert(V.Tilt()==0.);
        }
    }
}
