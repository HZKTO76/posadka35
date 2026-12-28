// c++ -std=c++20 -O1 unreal/Tests/FleetFilm.cpp -o FleetFilm && ./FleetFilm
#include "../Source/Posadka35/PosadkaStickers.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include "../Source/PosadkaBake/Private/P35Lanos.h"
#include "../Source/PosadkaBake/Private/P35Tico.h"
#include "../Source/PosadkaBake/Private/P35SamaraBumpers.h"
#include "../Source/PosadkaBake/Private/P35TorpBumpers.h"
#include "../Source/PosadkaBake/Private/P35FifteenBumper.h"
#include "../Source/PosadkaBake/Private/P35TenBumpers.h"
#include "../Source/PosadkaBake/Private/P35ElevenTail.h"
#include "../Source/PosadkaBake/Private/P35KalinaBumpers.h"
#include "../Source/PosadkaBake/Private/P35PrioraFront.h"
#include "../Source/PosadkaBake/Private/P35PrioraTail.h"
#include <cassert>
#include <cstdlib>
#include <iostream>

namespace
{
using PosadkaOrbit::Vec;
using PosadkaOrbit::Shot;
using PosadkaStickers::Point;

// Пара контрольных сечений после запекания. Ширина двери, вершина крыши,
// середина капота, передняя и задняя грани в сантиметрах кузова.
struct Sample { double Y,Roof,X,Hood,Front,Rear; };
constexpr Sample Measured[]={
    {80,146,132,90,210,210},
    {81.6,145.5,143,95.6,206,202},{80.9,140.19,148,89.18,205.2,192.1},
    {79.55,140.06,152,90.56,213.27,194.44},{82.3,140.79,152,88.72,215.22,216.8},
    {80.88,149.73,149,89.86,200.21,200.87},{86.2,146.8,157,93.8,220,215},
    {82.3,141.94,152,87.01,211.73,213.31},{83.2,95,148,88,204,199},
    {81.2,164,153,108.4,204,204},{81.6,145.5,143,96,206,202},
    {81.6,145.5,145,98,207,202},{80.9,140.16,148,88.57,205.2,192.1},
    {80.8,139.44,156,88.5,205.2,212.},{82.3,140.79,152,87.01,211.73,206.34},
    {80.55,140.87,152,92.65,213.29,212.11},{82.3,142.51,152,87.01,211.73,196.84},
    {81.2,164,128,108.4,179,179},{81.2,164,128,108.4,179,179},
    {86.2,143.8,157,90.8,220,215},{73.6,148.5,127,89.7,173.4,174.7},
    {81.6,145.5,143,95.6,205,202},{69,139.5,112.6,84.1,166.5,167},
    {82.55,143.2,136.25,86.4,199.5,201}
};
static_assert(std::size(Measured)==PosadkaLineup::Count);

struct Test
{
    int Count=0;
    double Worst=0.;

    void Camera(int Id,int Face,int W,int Tilt,double Orbit)
    {
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Id,true);
        auto Plan=PosadkaFleetFilm::View(Face,Id);
        Plan.Yaw+=Orbit;
        Rig.Look(Plan);
        const auto Frame=Rig.Tick(2.,W/720.,true);
        assert(!Rig.Flying());
        PosadkaStance::Motion Ride;
        Ride.Pivot=28.08*PosadkaLineup::WheelScale(Id);
        Ride.Drop=Tilt ? 4. : 0.;
        Ride.Applied.Value[1]=Tilt;
        const Shot Local{Ride.Body(Frame.Eye,true),Ride.Body(Frame.Target,true),Frame.Fov};

        // Проецируем вершины в экран через ориентацию камеры в системе
        // шасси. В обратную сторону передаём тот же локальный Shot, что в UE.
        const Vec D=Frame.Target-Frame.Eye,V=D*(1./D.Length());
        const double H=std::hypot(V.X,V.Y), Focal=W*.5/std::tan(Frame.Fov*PosadkaOrbit::Pi/360.);
        const Vec R{-V.Y/H,V.X/H,0.},U{-V.Z*V.X/H,-V.Z*V.Y/H,H};
        const int Side=Face==1 || Face==4 ? 1 : -1;
        const auto Screen=[&](Vec P)
        {
            const auto Q=Ride.Body(P)-Frame.Eye;
            const double X=W*.5+Focal*Q.Dot(R)/Q.Dot(V),Y=360.-Focal*Q.Dot(U)/Q.Dot(V);
            const double Unit=std::min(1.,W/1280.);
            if (Id && !Orbit)
            {
                // Панель вкладок и переключатель «Оба борта» занимают
                // верхние 106 единиц. Снизу оставляем 228 под редактор.
                assert(X>0 && X<W && Y>106.*Unit && Y<720.-228.*Unit);
            }
            return Point{X,Y};
        };
        const auto Check=[&](Vec P)
        {
            const auto [X,Y]=Screen(P);
            Point Hit;
            assert(PosadkaStickers::Project(Local,Face,W,720,X,Y,Hit,Ride.Applied.Pitch(),Id));
            const double Error=Face==5 ? std::hypot(90.*Hit.X-P.Y,220.*Hit.Y-P.X) :
                Face==1 || Face==3 ? std::hypot(220.*Hit.X-Side*P.X,80.+70.*Hit.Y-P.Z) :
                std::hypot(90.*Hit.X+Side*P.Y,65.+55.*Hit.Y-P.Z);
            Worst=std::max(Worst,Error);
            if (Error>(Id ? 1. : 1.e-6))
            {
                std::cerr<<"Model "<<Id<<" face "<<Face<<" at "<<P.X<<' '<<P.Y<<' '<<P.Z
                         <<" pitch "<<Tilt<<" orbit "<<Orbit<<" error "<<Error<<" cm\n";
                std::abort();
            }
            ++Count;
        };
        const auto& M=Measured[Id];
        const auto Box=PosadkaLineup::Layout(Id).Parked;
        if (Face!=5)
        {
            // Проверяем и габаритные углы, даже если на них нет наклеек.
            for (double X:{-Box.X,Box.X}) for (double Y:{-Box.Y,Box.Y})
                for (double Z:{10.,2.*Box.Z}) Screen({X,Y,Z});
        }
        else for (double Y:{-50.,50.})
        {
            Screen({M.Front,Y,PosadkaLineup::Offroad(Id) ? 104. : 88.});
            Screen({-M.Rear,Y,20.});
            Screen({-M.Rear,Y,100.});
        }
        if (Face==5)
        {
            Check({Id==8 ? -154. : -50.,0,M.Roof});
            Check({M.X,0,M.Hood});
        }
        else if (Face==1 || Face==3)
            for (double X:{-51.,16.,49.}) Check({X,M.Y*Side,63.});
        else for (double Y:{-29.,25.}) Check({Side>0 ? M.Front : -M.Rear,Y,43.});

        if (Id==PosadkaLineup::Tico)
        {
            namespace SX=PosadkaBake::Tico;
            const auto Vertex=[&](PosadkaBake::Niva::Vec P){Check({P.X,P.Y,P.Z});};
            if (Face==5)
                for (double Along:{.02,.17,.5,.75,.94}) for (double Q:{-.92,0.,.92})
                    Check({std::lerp(SX::HatchX,SX::HeaderX,Along),56.75*Q,SX::RoofZ(Along,Q)});
            if (Face==1 || Face==3)
                for (double X:{-151.,-131.,-107.,-50.,23.,76.,102.,144.})
                    for (double Z:{59.,68.,72.,78.,83.})
                        if (X<64. || Z<SX::Lid((X-64.)/(SX::Tip-64.)))
                            Vertex(SX::Body::FlankPoint(Side,X,Z));
            if (Face==2 || Face==4)
                for (double Q:{-.94,-.76,-.5,0.,.5,.76,.94})
                {
                    for (double Z:{23.,27.,32.,43.,50.,53.})
                        Vertex(SX::Body::BumperPoint(Face==2,Q,Z));
                    if (Face==2)
                        for (double Height:{.01,.13,.29,.46,.7,.84,.95,.99})
                        {
                            const double Z=54.54+33.46*Height;
                            Vertex(SX::Body::EndPoint(true,Q*(53.68+1.24*Height),Z,
                                .49*std::sin(Height*SX::Pi)+.33*SX::Smooth(58.,60.2,Z)*SX::Smooth(66.,60.5,Z)));
                        }
                }
        }
        if (Id==PosadkaLineup::Lanos && Face==2)
        {
            using Body=PosadkaBake::Lanos::Shell;
            const auto Vertex=[&](PosadkaBake::Niva::Vec P){Check({P.X,P.Y,P.Z});};
            for (double Q:{-.97,-.74,-.42,0.,.42,.74,.97})
                for (double Z:{24.,28.,37.,44.,53.,57.}) Vertex(Body::Skirt(true,Q,Z));
            for (double Q:{-.98,-.7,-.52,-.436,-.4,-.2,0.,.2,.4,.436,.52,.7,.98})
                for (double T:{.03,.18,.27,.32,.45,.55,.63,.69,.79,.85,.88,.94,.97,.99})
                {
                    const auto P=Body::TailPoint(Q,T);
                    if (T>=.79 && std::hypot(Q/.419,(T-.745)/.059)>1.)
                        assert(std::abs(PosadkaFleetFilm::Detail::LanosRear({P.X,P.Y,P.Z})+P.X)<.01);
                    // Под номером видим сам знак. Вокруг него проверяем
                    // утопленную штамповку и возврат на внешний лист.
                    if (std::abs(P.Y)<=26. && std::abs(P.Z-78.2)<=5.6) continue;
                    if (std::hypot(Q/.419,(T-.745)/.059)>1.) Vertex(P);
                }
            for (double Along:{-.72,-.5,0.,.5,.72})
                Vertex(Body::TailPoint(.419*Along,.745,3.08+.69*(1.-Along*Along)));
            for (double Y:{-25.,0.,25.}) for (double Z:{73.,78.2,83.4}) Check({-195.25,Y,Z});
        }
        if (Id==PosadkaLineup::Kalina)
        {
            namespace Shell=PosadkaBake::KalinaShape;
            namespace Panels=PosadkaBake::KalinaPanels;
            const auto OnSheet=[&](Shell::V3 P){Check({P.X,P.Y,P.Z});};
            if (Face==5)
            {
                for (double T:{-.96,-.78,-.43,0.,.31,.56,.85,.96})
                    for (double Along:{0.,.05,.19,.44,.69,.88,1.})
                    {
                        OnSheet(Shell::RoofPoint(T,Along));
                        OnSheet(Panels::Hood(T,Along));
                        // За скруглённую кромку крышки луч из верхнего
                        // ракурса не попадает. Её проверяем на виде сзади.
                        if (Along>=.19) OnSheet(Panels::Ledge(T,Along));
                    }
            }
            else if (Face==1 || Face==3)
            {
                for (double X:{-101.,-76.,-38.,8.,63.,81.})
                    for (double Z:{32.,48.,67.,82.,90.})
                        if (X>=Shell::RearCut(Z)) OnSheet(Shell::Side(Side,X,Z));
            }
            else
            {
                for (int S:{-1,1}) for (double Across:{.05,.26,.39,.54,.65,.72})
                    for (double Along:{.14,.39,.63,.87,.97})
                        OnSheet(PosadkaBake::KalinaBumpers::Surface(Side,S,0,Across,Along));
                if (Face==2)
                {
                    for (int S:{-1,1}) for (double Across:{.44,.57,.65,.69,.72,.74})
                        for (double Along:{.19,.23,.27,.31,.95,.99})
                            OnSheet(PosadkaBake::KalinaBumpers::Surface(-1,S,0,Across,Along));
                    for (double T:{-.92,-.51,-.3,0.,.49,.84})
                        for (double Along:{0.,.12,.3,.51,.7,.87,1.}) OnSheet(Panels::Boot(T,Along));
                }
            }
        }
        if (Id==PosadkaLineup::Priora)
        {
            using namespace PosadkaBake;
            const auto OnSheet=[&](Coachwork::V3 P){Check({P.X,P.Y,P.Z});};
            if (Face==5)
            {
                Check({-90.,50.,135.});
                Check({-30.,54.,138.08});
                Check({15.,45.,134.99});
                for (double Across:{-.98,-.83,-.71,-.59,-.28,0.,.42,.67,.74,.87,.99})
                    for (double T:{0.,.03,.12,.33,.64,.86,.98,1.})
                    {
                        auto P=PrioraFront::Bonnet(std::abs(Across),T);
                        P.Y=std::copysign(P.Y,Across);
                        OnSheet(P);
                        if (T<=.98) OnSheet(PrioraBoot::DeckPoint(55.*Across,T));
                    }
            }
            else if (Face==1 || Face==3)
            {
                // Сечения по наружным треугольникам панелей 0, 2, 3, 8…13.
                Check({-201.,66.95*Side,25.});
                Check({-201.,76.14*Side,34.});
                Check({-201.,66.85*Side,90.});
                Check({-196.,81.65*Side,43.});
                Check({-191.,72.46*Side,87.});
                Check({-184.,81.64*Side,34.});
                Check({-176.,74.75*Side,87.});
                Check({-156.,80.16*Side,61.});
                Check({-143.,82.99*Side,56.});
                Check({-134.,83.16*Side,61.});
                Check({-119.,83.41*Side,63.});
                Check({-119.,81.23*Side,87.});
                Check({-91.,81.85*Side,56.});
                Check({-65.,77.22*Side,26.});
                Check({-51.,80.98*Side,87.});
                Check({16.,76.87*Side,19.91});
                Check({49.,79.5*Side,35.});
                Check({119.,83.03*Side,63.});
                Check({170.,83.69*Side,43.});
                Check({170.,75.80*Side,81.});
                Check({182.,80.02*Side,63.});
                Check({188.,81.83*Side,43.});
            }
            else if (Face==4)
            {
                FRefinedSection Paint,Trim,Lamps;
                const PrioraBumper::Mould Cover{Paint,Trim,Lamps,0};
                for (double A:{-74.,-66.,-52.,-31.,-29.,0.,25.,34.,46.,62.,72.})
                    for (int I:{4,9,14,17,20,23})
                    {
                        const auto P=Cover.Outer(A,PrioraBumper::Upper[I]);
                        Check({P.Position[0],P.Position[1],P.Position[2]});
                    }
            }
            else
            {
                FRefinedSection Paint,Trim;
                const PrioraTail::Fascia Cover{0,Paint,Trim};
                for (double A:{-74.,-68.,-56.,-45.,-29.,0.,29.,35.5,49.,61.,68.,73.})
                    for (double Height:{28.,31.,34.,39.,43.,47.,51.,53.,54.5}) OnSheet(Cover.Surface(A,Height));
                for (double A:{-50.,-41.,-30.,-25.,0.,23.,30.,34.,42.,51.})
                    for (double Height:{57.,59.,61.,67.,74.,76.,79.,87.,94.,96.}) OnSheet(PrioraBoot::Outside(A,Height));
            }
        }
        else if (PosadkaLineup::TenFamily(Id))
        {
            const bool Hatch=Id==PosadkaLineup::Twelve,Wagon=Id==PosadkaLineup::Eleven;
            if (Face==5)
            {
                if (Wagon)
                {
                    Check({-175.86,0.,139.68});
                    Check({-169.,0.,140.30});
                    Check({-140.,-54.,137.65});
                    Check({-105.,25.,140.48});
                    Check({-70.,54.,138.85});
                    Check({-30.,54.,139.04});
                    Check({-20.,45.,139.74});
                    Check({15.,45.,134.99});
                }
                else if (Hatch)
                {
                    Check({-192.,50.,96.53});
                    Check({-185.,25.,101.08});
                    Check({-180.,0.,103.06});
                    Check({-126.,0.,139.50});
                    Check({-124.,25.,139.69});
                    Check({-115.,50.,139.68});
                    Check({-110.,25.,140.94});
                    Check({-90.,25.,141.07});
                    Check({-70.,54.,138.83});
                    Check({-30.,54.,139.58});
                    Check({-20.,45.,141.15});
                    Check({15.,45.,135.05});
                }
                else
                {
                    Check({-200.,50.,94.82});
                    Check({-195.,40.,97.32});
                    Check({-160.,20.,101.67});
                    Check({-90.,50.,135.});
                    Check({-70.,25.,138.08});
                    Check({-30.,54.,138.08});
                    Check({-20.,45.,139.74});
                    Check({15.,45.,134.99});
                }
                Check({110.,25.,95.22});
                Check({165.,45.,84.07});
                Check({180.,0.,81.42});
                Check({190.,45.,78.23});
                Check({195.,25.,77.03});
                Check({200.,45.,72.61});
                Check({203.,0.,72.6});
            }
            if (Face==1 || Face==3)
            {
                if (Wagon)
                {
                    Check({-140.,80.59*Side,85.});
                    Check({-161.,77.63*Side,89.});
                    Check({-155.,80.15*Side,65.});
                    Check({-170.,73.58*Side,95.});
                    Check({-175.,73.65*Side,92.});
                    Check({-185.,78.81*Side,75.});
                    Check({-189.,74.86*Side,85.});
                    Check({-189.,72.63*Side,89.});
                    Check({-195.,79.13*Side,40.});
                }
                Check({-65.,77.22*Side,26.});
                Check({-51.,80.98*Side,87.});
                Check({16.,81.91*Side,56.});
                Check({49.,79.5*Side,35.});
                Check({49.,79.99*Side,87.});
            }
            if (Face==2 || Face==4)
            {
                if (Hatch && Face==2)
                {
                    Check({-193.21,54.,60.});
                    Check({-196.91,-25.,75.});
                    Check({-197.28,0.,90.});
                    Check({-193.54,45.,95.});
                    Check({-191.19,-25.,98.});
                    Check({-185.74,45.,100.});
                    Check({-183.78,0.,102.});
                }
                const PosadkaBake::TenBumpers::Bumper Cover{Face==4,0,Wagon};
                for (int I:{-58,-35,-12,12,35,58}) for (int J:{7,17,20,24,26})
                {
                    const auto P=Cover.Surface(I,J);
                    Check({P.Position[0]+(Hatch && Face==2 ? 9.5 : 0.),P.Position[1],P.Position[2]});
                }
                if (Wagon && Face==2)
                {
                    for (int I:{0,33,54,56,57,59,62,64}) for (int J:{6,10,15,18,22,29,37,42})
                    {
                        const auto P=Cover.Surface(I,J);
                        Check({P.Position[0],P.Position[1],P.Position[2]});
                    }
                    for (double A:{-55.,-30.,0.,25.,34.,49.}) for (double Z:{47.43,53.,60.65,81.,86.,92.,96.,99.32})
                    {
                        const auto P=PosadkaBake::Eleven::Tail(A,Z);
                        Check({P.X,P.Y,P.Z});
                    }
                }
            }
        }
        if (Id==PosadkaLineup::Fifteen)
        {
            if (Face==5)
            {
                Check({-70.,25.,139.22});
                Check({15.,45.,136.3});
                Check({110.,25.,97.62});
                Check({180.,45.,82.77});
                Check({190.,0.,78.6});
                Check({195.,25.,75.88});
                Check({200.,45.,74.89});
                Check({205.,0.,70.21});
            }
            if (Face==1 || Face==3)
            {
                Check({-65.,75.76*Side,26.});
                Check({16.,80.35*Side,56.});
                Check({49.,78.47*Side,87.});
            }
            if (Face==2 || Face==4)
            {
                for (int I:{-37,-18,18,37}) for (int J:{7,17,20,40,44})
                {
                    const auto P=Face==2 ? PosadkaBake::FifteenBumper::At(I,J,false) :
                        PosadkaBake::TorpBumpers::Bumper{true}.At(I,J,false);
                    Check({P.Position[0],P.Position[1],P.Position[2]});
                }
            }
        }
        if (Id==PosadkaLineup::Torp)
        {
            if (Face==5)
            {
                Check({-90.,25.,137.29});
                Check({15.,45.,135.23});
                Check({110.,25.,95.74});
                Check({185.,0.,84.04});
                Check({190.,45.,83.1});
                Check({195.,0.,79.99});
                Check({200.,25.,75.53});
                Check({205.,0.,70.86});
            }
            if (Face==1 || Face==3)
            {
                Check({-65.,75.42*Side,26.});
                Check({16.,79.34*Side,56.});
                Check({49.,77.3*Side,87.});
            }
            if (Face==2 || Face==4)
            {
                const PosadkaBake::TorpBumpers::Bumper Cover{Face==4};
                for (int I:{-37,-18,18,37}) for (int J:{7,17,20,40,44})
                {
                    const auto P=Cover.At(I,J,false);
                    Check({P.Position[0],P.Position[1],P.Position[2]});
                }
            }
        }
        if (PosadkaLineup::Samara(Id))
        {
            if (Face==5)
            {
                Check({185.,0.,Id==13 ? 82.76 : Id==12 ? 83.53 : 84.43});
                Check({190.,0.,Id==13 ? 81.72 : Id==12 ? 82.71 : 83.68});
                Check({195.,0.,Id==13 ? 80.04 : Id==12 ? 81.19 : 82.35});
            }
            if (Face==2 || Face==4)
            {
                const PosadkaBake::SamaraBumpers::Shell Cover{Face==4,Id==13};
                for (int I:{-24,-18,18,24}) for (int J:{7,17,35,38})
                {
                    const auto P=Cover.At(I,J,false);
                    Check({P.Position[0],P.Position[1],P.Position[2]});
                }
            }
        }
        if (Id==PosadkaLineup::Matiz)
        {
            using Body=PosadkaBake::Matiz::Shell;
            const auto Vertex=[&](PosadkaBake::Niva::Vec P){Check({P.X,P.Y,P.Z});};
            if (Face==5)
            {
                for (double A:{.08,.35,.70,.94}) for (double B:{.18,.5,.82})
                    Vertex(Body::Profile(Body::Canopy(A,B)));
                for (double X:{91.,115.,131.,149.}) for (double Y:{-32.,0.,32.})
                    Vertex(Body::Bonnet(X,Y));
            }
            else if (Face==1 || Face==3)
                for (double X:{-78.,-25.,18.,65.}) for (double Z:{32.,60.,86.})
                    Vertex(Body::SkinPoint(Side,X,Z));
            else
            {
                for (double T:{-.68,0.,.68}) for (double Z:{30.,44.,51.}) Vertex(Body::Lip(Face==2,T,Z));
                if (Face==2) Vertex(Body::HatchPoint(-36.,84.));
            }
        }
        if (PosadkaLineup::Offroad(Id) && Face==5)
            for (double X:{85.,120.,157.}) for (double Y:{-42.,42.})
                Check({X+(Id==9 ? 25. : 0.),Y,PosadkaBake::Niva::Car::HoodZ(X,Y)});
    }
};
}

int main()
{
    Test T;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (int Face=1;Face<=5;++Face)
    for (int Width:{960,1280,1720,2560})
    for (int Tilt:{-10,0,10})
    for (double Orbit:{-.14,0.,.14}) T.Camera(Id,Face,Width,Tilt,Orbit);
    Point P;
    const Shot Outside{{0.,520.,80.},{0.,0.,80.},60.};
    for (int Face:{0,3,5,6}) assert(!PosadkaStickers::Project(Outside,Face,1280,720,640,360,P,0.,20));
    for (int Id:{-1,PosadkaLineup::Count}) assert(!PosadkaStickers::Project(Outside,1,1280,720,640,360,P,0.,Id));
    std::cout<<"FleetFilm OK, "<<T.Count<<" points, max error "<<T.Worst<<" cm\n";
}
