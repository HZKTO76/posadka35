// №93. Перемещение по общей длине ленты и видимость подписей между склейками.
// Старт и остановка механизма заданы в шкале PCM.
#include "PosadkaSummitScene.h"
#include <cassert>
#include <cstdio>

int main()
{
    namespace T=PosadkaTape;
    namespace X=PosadkaSummit;
    using PosadkaFirst::Point;
    struct Prop {Point P; double Yaw=0.,Pitch=0.,Roll=0.;};
    int Tris=0;
    for (int J=T::Studio;J<T::Count;++J)
    {
        const auto M=X::Part(int(X::Splash)+J,true);
        assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
        for (auto I:M.Indices) assert(I<M.Vertices.size());
        Tris+=int(M.Indices.size()/3);
        if (J==T::Pickup || J==T::Supply)
            for (const auto& P:M.Vertices)
                assert(std::hypot(P.Position[1],P.Position[2])<1. && P.Position[0]<=.001);
    }
    assert(Tris<30000); // Повторный экспорт колонок и дисплея дал бы 78 893.
    std::puts("hz,cue,triangles_added,travel_cm,roll_supply,roll_pickup,record_frames");
    for (int Hz:{30,60,120}) for (int Id:{49,50,51})
    {
        X::Take V;
        V.DealMade=V.Pass=true;V.Pick=3;V.CopyTape=Id>49;V.DuoCredit=Id==51;
        V.Cut(X::Phase::Tape);
        double Last=0.;
        int Lit=0,Start=0,Next=0;
        for (int I=0;I<=6*Hz;++I)
        {
            const double Ms=1000.*I/Hz,End=Id==49 ? 1650.:4850.;
            const auto Visible=[&](int J){return X::Visible(V,X::Splash+J);};
            const double D=T::Travel(V);
            assert(D>=Last-1.e-7 && D-Last<=4.76/Hz+1.e-7);
            if (Ms<=350.) assert(D<1.e-6);
            if (Ms>=End) assert(std::abs(D-4.76*((End-350.)*.001-.080))<1.e-6);
            assert(Visible(T::Pilot)==(Id>49 && Ms>=350. && Ms<4850.));
            assert(Visible(T::Local)==(Id==49 && Ms>=1650.));
            assert(Visible(T::Tsarev)==(Id>49 && Ms>=5150.));
            assert(Visible(T::Utug)==(Id==51 && Ms>=5500.));
            Lit+=Visible(T::Pilot);
            for (int J:{int(T::Supply),int(T::Pickup)})
            {
                const int Part=X::Splash+J;
                assert(Visible(J) && X::Moves(V,Part));
                const auto A=X::Motion<Prop>(V,Part);
                const bool Left=J==T::Supply;
                assert(A.P.Y==(Left ? -T::ReelY:T::ReelY) && A.P.X==T::ReelX && A.P.Z==T::ReelZ);
                const double Length=(Left ? -A.Roll:37.-A.Roll)*std::numbers::pi/180.*(Left ? 1.69:1.37);
                assert(std::abs(Length-D)<1.e-6);
            }
            const auto Shot=X::Camera(V);
            assert(Shot.Cut==(Ms<1950. ? 1130:Ms<4150. ? 1131:1132));
            Start+=Shot.Cut==1130;Next+=Shot.Cut==1131;
            Last=D;
            if (I<6*Hz) V.Advance(1./Hz,0,true,false);
        }
        assert(Start>0 && Next>0 && V.Now==X::Phase::LastFrame && V.TapeCue()==Id);
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%d\n",Hz,Id,Tris,Last,
            T::Motion<Prop>(V,T::Supply).Roll,T::Motion<Prop>(V,T::Pickup).Roll,Lit);
    }
}
