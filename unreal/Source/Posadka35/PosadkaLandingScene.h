// №89. Мокрый дощатый настил, ящики, сорванные секции и сходня к воде.
// Линь и круг того же размера, что в спасении на понтоне в №75.
#pragma once
#include "PosadkaLandingStage.h"
#include "PosadkaLandingCaptain.h"
#include "PosadkaPierSet.h"
#include "PosadkaRotorScene.h"

namespace PosadkaLanding
{
namespace Harbour
{
namespace Pontoon=PosadkaPier::Set::Detail;
namespace Inlet=PosadkaBackwater::Set::Detail;
constexpr Finish Oak{0x442b1c,.47f,.008f},Wet{0x22190e,.31f,.023f},Resin{0x674728,.5f,.002f},
    Zinc{0x64635a,.42f,.68f},Paint{0x124052,.48f,.31f},Rust{0x5a200f,.79f,.15f},
    Iron{0x191c1c,.53f,.57f},Lamp{0xffce7f,.2f,.014f},Yellow{0xc37e1c,.55f,.091f};

inline void Cleat(Mesh& M,double X,double Y)
{
    Shell(M,{X,Y,0.},Axis::Top,44.,17.,4.12,3.8,Iron,5,1.21);
    for (double S:{-1.,1.})
    {
        Tube(M,Iron,3.8,15,0.,{{X,Y+9.*S,4.},{X,Y+9.*S,22.}});
        for (double K:{-6.,6.}) Tube(M,Zinc,1.23,6,0.,{{X+K,Y+16.*S,3.1},{X+K,Y+16.*S,5.42}});
    }
    Tube(M,Zinc,3.63,16,0.,{{X,Y-22.,23.},{X,Y+22.,23.}});
}

inline void Dock(Mesh& M)
{
    Noise G{8924};
    for (int J=0;J<79;++J)
    {
        const double X=-10.-20.*J;
        const auto Wood=Shade(Oak,.65+.64*G.Next());
        Shell(M,{X,0.,-7.9},Axis::Top,442.,19.77,7.9,.84,Wood,3,.58);
        for (double Y:{-195.,-89.,89.,195.})
        {
            Tube(M,Iron,.78,7,0.,{{X,Y,-.5},{X,Y,.11}});
            Stroke(M,{X,Y,.11},.14,.86,.052,Zinc);
        }
        for (int I=0;I<15;++I)
        {
            const double Y=-190.+G.Next()*380.;
            Stroke(M,{X+17.*G.Next()-8.5,Y,-.003},.11+.27*G.Next(),8.+48.*G.Next(),.038,
                   Shade(Wood,I%3 ? .7:1.26));
        }
    }
    for (double S:{-1.,1.})
    {
        const double Y=211.*S;
        Stroke(M,{-789.,Y,-19.},1578.,16.,23.,Wet);
        Stroke(M,{-789.,Y,-13.},1578.,19.,3.56,Iron);
        for (int J=0;J<9;++J)
        {
            const double X=-32.-188.*J;
            Tube(M,Wet,13.,22,0.,{{X,Y,-127.},{X,Y,35.}});
            for (double Z:{-16.,16.,31.}) Tube(M,Iron,13.55,20,0.,{{X,Y,Z},{X,Y,Z+4.26}});
            Tube(M,Yellow,13.14,22,0.,{{X,Y,7.},{X,Y,16.}});
            if (S<0.) continue;
            Tube(M,Paint,3.82,13,0.,{{X,Y,33.},{X,Y,101.}});
            Tube(M,Zinc,4.1,14,0.,{{X,Y,91.},{X,Y,98.}});
            if (J<8)
            {
                Tube(M,Zinc,2.83,13,0.,{{X,Y,101.},{X-188.,Y,101.}});
                Tube(M,Paint,1.85,10,0.,{{X,Y,65.},{X-188.,Y,65.}});
            }
        }
    }
    // Смещаем мачты на дальнюю сторону линии движения камеры.
    for (double X:{-1289.,-623.,-82.})
    {
        Tube(M,Paint,4.16,16,25.,{{X,193.,1.},{X,193.,336.},{X,112.,336.},{X,112.,308.}});
        Shell(M,{X,193.,0.},Axis::Top,23.,23.,6.1,2.89,Iron);
        for (int J=0;J<5;++J)
            Tube(M,J%2 ? Iron:Yellow,4.39,13,0.,{{X,193.,15.+12.*J},{X,193.,27.+12.*J}});
        M.Part({X,112.,301.},Axis::Top,0.,0.,12,{
            {-9.,7.,-63.,Lamp},{-5.,9.,-17.,Lamp},{1.,9.6,0.,Lamp},
            {1.12,19.,-71.,Paint},{4.,19.3,17.,Paint},{11.,7.2,62.,Paint},{15.,6.,22.,Iron}});
        for (int K=0;K<4;++K)
        {
            const double A=K*Pi*.5;
            Tube(M,Zinc,.41,7,0.,{{X+10.*std::cos(A),112.+10.*std::sin(A),294.},
                                  {X+10.*std::cos(A),112.+10.*std::sin(A),303.}});
        }
    }
    for (double X:{-944.,-486.,-16.}) Cleat(M,X,-113.);
    // Лестница начинается вровень с краем настила. Руки шкипера
    // проходят между дугами, ноги остаются в воде у последней перекладины.
    for (double Y:{-30.,33.})
    {
        Tube(M,Zinc,2.1,16,8.,{{-14.,Y,1.},{-14.,Y,43.},{12.,Y,43.},{12.,Y,-146.}});
        Shell(M,{-14.,Y,0.},Axis::Top,11.,11.,2.21,2.73,Iron);
    }
    for (int K=0;K<5;++K)
        Tube(M,Iron,1.73,14,0.,{{12.,-30.,-21.-K*28.},{12.,33.,-21.-K*28.}});
    const auto Sign=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,222.,64.,4.3,4.1,Paint,6,1.06);
    Plaque(M,{-4.31,0.,0.},217.,59.,.96,3.3,TapeWhite);
    Plaque(M,{-5.28,0.,0.},213.,55.,.81,2.91,Coat);
    Type(M,{-6.13,0.,9.1},U"КУБЕНА",18.,TapeWhite,false);
    Type(M,{-6.13,0.,-12.},U"ПРИЧАЛ  03",8.,Yellow,false);
    for (double S:{-82.,82.})
    {
        Tube(M,Zinc,2.43,12,0.,{{1.,S,-178.},{1.,S,24.}});
        for (double Z:{-24.,24.}) Disk(M,{-6.01,S,Z},1.43,.72,Zinc,4);
    }
    Yaw(M,Sign,{-394.,193.,179.},90.);
}

inline void Cases(Mesh& M)
{
    for (int J=0;J<3;++J)
    {
        const auto Begin=M.Vertices.size();
        Shell(M,{0.,0.,0.},Axis::Top,96.,99.,9.,1.7,Wet);
        for (int K=-4;K<=4;++K)
            Shell(M,{0.,10.45*K,9.},Axis::Top,10.28,95.,77.,.72,K%3 ? Oak:Resin,3,.32);
        for (double S:{-1.,1.})
        {
            for (double Z:{12.,81.})
                Shell(M,{-47.,0.,Z},Axis::Face,99.,11.1,4.,1.,Resin);
            for (double Y:{-36.,36.}) for (double Z:{12.,81.})
                Disk(M,{-50.9,Y,Z},.87,.59,Iron,3);
            Shell(M,{0.,S*46.,86.},Axis::Top,8.2,99.,4.4,1.1,Grain);
            Tube(M,Iron,1.83,9,3.82,{{-51.79,31.*S,2.},{-51.79,31.*S,91.},
                {49.33,31.*S,91.},{49.33,31.*S,2.}});
            Tube(M,Iron,1.84,9,0.,{{31.*S,-48.,3.},{31.*S,-48.,88.}});
        }
        Plaque(M,{-47.67,0.,47.},51.,27.,.83,2.6,Paper);
        Type(M,{-48.59,0.,52.},U"ГРУЗ",7.83,Ink,false);
        Type(M,{-48.59,0.,41.},U"35  04",5.1,Ink,false);
        Yaw(M,Begin,{-104.+(J==1 ? 23.:0.),80.+(J==1 ? -105.:0.),J==2 ? 93.:0.},J==1 ? 13.:0.);
    }
}
inline void Failure(Mesh& M,bool Fallen)
{
    // Выносная секция за местом погрузки. В момент обрыва остаются
    // надломленные концы лаг и провисший страховочный трос.
    for (int I=0;I<9;++I)
    {
        const double X=12.+I*23.;
        const double Z=Fallen ? -37.-17.*std::sin(I*3.2+1.3):0.;
        if (Fallen && I%3) continue;
        Shell(M,{X,75.,Z-7.},Axis::Top,112.,22.8,7.,.87,Oak);
    }
    if (!Fallen)
    {
        for (double Y:{26.,124.})
            Stroke(M,{103.,Y,-14.},202.,9.,16.,Wet);
        return;
    }
    for (int K=0;K<14;++K)
    {
        const double D=K*3.7;
        Tube(M,Resin,1.13,7,0.,{{-8.,168.+D,-8.},{12.+8.74*std::cos(D),168.+D,-17.+5.*std::sin(D)}});
    }
    Tube(M,Zinc,.83,9,16.,{{-5.,191.,12.},{64.,201.,-22.},{163.,213.,-44.}});
}

inline void RampBoards(Mesh& M)
{
    for (int J=0;J<17;++J)
    {
        const double X=6.5+J*13.;
        const auto Begin=M.Vertices.size();
        const auto H=Drop(X+6.5),L=Drop(X-6.5);
        Shell(M,{0.,0.,-3.7},Axis::Top,87.,std::hypot(12.81,H-L),3.7,.68,J%3 ? Wet:Oak,3,.32);
        Stroke(M,{0.,0.,.08},2.19,73.,.24,Iron);
        const double A=std::atan2(L-H,13.);
        for (auto K=Begin;K<M.Vertices.size();++K)
        {
            auto& V=M.Vertices[K];
            for (float* Q:{V.Position,V.Normal})
            {
                const double DX=Q[0],DZ=Q[2];
                Q[0]=float(DX*std::cos(A)-DZ*std::sin(A));
                Q[2]=float(DX*std::sin(A)+DZ*std::cos(A));
            }
            V.Position[0]+=float(X);V.Position[1]+=128.f;V.Position[2]-=float((H+L)*.5);
        }
    }
    for (double Y:{87.,169.})
    {
        Tube(M,Zinc,2.41,11,16.,{{-5.,Y,-4.},{20.,Y,-4.},{201.,Y,-94.},{224.,Y,-94.}});
        Tube(M,Yellow,2.21,12,0.,{{-5.,Y,-1.},{23.,Y,-1.8}});
    }
}

inline void Wake(Mesh& M,bool Dog)
{
    // Три расходящихся гребня с разрывами пены на подветренной стороне.
    for (int K=0;K<3;++K)
        Drapery(M,108,9,[=](double U,double V)
        {
            const double A=2.*Pi*U;
            const double R=(Dog ? 18.:26.)+13.*K+10.*V+2.11*std::cos(7.*A+.76*K);
            const double H=std::sin(Pi*V)*(4.19+.54*std::sin(16.*A-K)+.28*std::cos(39.*A));
            return Point{R*std::cos(A),R*std::sin(A),-1.67+H};
        },[=](double U,double V)
        {
            const double Kink=std::sin(57.*U+K*6.)+.73*std::sin(157.*U+K);
            return V>.25 && V<.72 && Kink>.49 ? Finish{0x7095a4,.38f,.016f}:Finish{0x133649,.18f,.02f};
        });
}

inline void Buoyancy(Mesh& M)
{
    Pontoon::Lifering(M);
    // На правом борту пёс может схватить свободный леер без острых скоб.
    Tube(M,Pontoon::CordDye,.46,10,2.65,{{-18.,-22.,2.},{-22.,-22.,8.},{-24.,-18.,1.}});
}

inline Mesh SpareCollar()
{
    Mesh M;
    Hound::Anatomy::Collar(M);
    Yaw(M,0,{-31.6,0.,-60.6},0.);
    return M;
}
}

inline PosadkaStory::Handset::Mesh Part(int I)
{
    using namespace Harbour;
    if (I>=DogBase && I<Total) return Hound::Build(I-DogBase);
    Mesh M;
    switch (I)
    {
    case Deck:Dock(M);break;
    case Goods:Cases(M);break;
    case Gate:case Broken:Failure(M,I==Broken);break;
    case Slipway:RampBoards(M);break;
    case Surface:
        Pontoon::Inlet(M,{});
        Yaw(M,0,{0.,0.,WaterZ},0.);
        break;
    case Bank:Inlet::Shore(M,false);break;
    case Sky:Inlet::SkyWall(M);break;
    case Launch:return PosadkaRotor::Location::Boat();
    case Ring:Buoyancy(M);break;
    case Spume:return PosadkaPier::Set::Piece({},PosadkaPier::Foam);
    case WaveMan:case WaveDog:Wake(M,I==WaveDog);break;
    case Shoulders:return Jacket();
    case Cap:return CaptainHead();
    case ReachArm:case HurtArm:return Sleeve(I==HurtArm);
    case Boots:return Trousers();
    case Collar:return SpareCollar();
    default:
        if (I>=Rope0 && I<=RopeEnd)
            Tube(M,Pontoon::CordDye,.46,9,0.,{{0.,0.,0.},{LineLength(I),0.,0.}});
        break;
    }
    return M;
}
}
