// Оборудование поста 35. Запекается один раз в геометрию мастерской.
// Металл, краска и резина используют существующий MI_Garage_1 с параметрами в UV0.
#pragma once
#include "P35Refine.h"
#include <array>
#include <numbers>

namespace PosadkaBake::Bay
{
using Index=std::uint32_t;
constexpr double Circle=2.*std::numbers::pi;

struct V
{
    double X=0,Y=0,Z=0;
    V operator+(V B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    V operator-(V B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    V operator*(double S) const { return {X*S,Y*S,Z*S}; }
    double Dot(V B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    V Cross(V B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
    V Unit() const { return *this*(1./std::sqrt(Dot(*this))); }
};
constexpr V AxisX{1,0,0},AxisY{0,1,0},AxisZ{0,0,1};

struct Coat
{
    unsigned RGB;
    float Rough=.55f,Metal=.12f;
};
constexpr Coat Iron{0x535956,.48f,.73f}, Enamel{0x97362a,.42f,.10f}, Blue{0x386376,.44f,.13f},
    Grey{0x7c807d,.49f,.23f}, Polished{0xbabbb1,.27f,.9f}, Brass{0xb58b50,.37f,.76f},
    Rubber{0x222326,.84f,0}, Black{0x303638,.41f,.28f}, Label{0xd5cdb1,.72f,0},
    Oxide{0x753f28,.85f,.19f}, Amber{0xd69538,.43f,.11f}, Dark{0x161b1f,.88f,0},
    Steel{0x858d8d,.37f,.82f}, Teal{0x38625f,.45f,.09f};

class Builder
{
    FRefinedSection& Mesh;
    // Локальные X по стене, Y в зал, Z вверх. Все размеры — сантиметры.
    V Base{},Along=AxisX;
    unsigned Seed=39835;
    double UnitNoise() { Seed=1664525u*Seed+1013904223u; return (Seed>>8)*(1./16777216.); }
    V World(V P) const { return Along*P.X+AxisZ.Cross(Along)*P.Y+AxisZ*P.Z; }
    Index Put(V P,V N,Coat M)
    {
        P=Base+World(P);
        N=World(N);
        // Запыление у пола и лёгкая неоднородность покрытия на кромках.
        const double Gain=(.94+.10*UnitNoise())*(1.-.22*std::max(0.,1.-P.Z/24.));
        const auto Byte=[&](unsigned Value)
        {
            const double S=(Value&255)/255.;
            return std::uint8_t(std::min(255.,.5+255.*Gain*std::pow((S+.055)/1.055,2.4)));
        };
        Mesh.Vertices.push_back({{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
            {-12.f-M.Rough,-12.f-M.Metal},{Byte(M.RGB>>16),Byte(M.RGB>>8),Byte(M.RGB),255}});
        return Index(Mesh.Vertices.size()-1);
    }
    // В P35M обход по часовой стрелке в численных координатах UE.
    void Tri(Index A,Index B,Index C)
    {
        const auto Read=[](const float* P){return V{P[0],P[1],P[2]};};
        const auto& VA=Mesh.Vertices[A];
        const V P=Read(VA.Position),U=Read(Mesh.Vertices[B].Position)-P,W=Read(Mesh.Vertices[C].Position)-P;
        if (U.Cross(W).Dot(Read(VA.Normal))>0) std::swap(B,C);
        Mesh.Indices.insert(Mesh.Indices.end(),{A,B,C});
    }
    void Face(V P,V U,V W,V N,Coat M)
    {
        const auto I=Put(P-U-W,N,M);
        Put(P+U-W,N,M);
        Put(P+U+W,N,M);
        Put(P-U+W,N,M);
        Tri(I,I+1,I+2);
        Tri(I,I+2,I+3);
    }
    void Box(V P,V Size,Coat M,double Bevel=0.,double Angle=0.)
    {
        const V Axes[]={{std::cos(Angle),std::sin(Angle),0},{-std::sin(Angle),std::cos(Angle),0},AxisZ};
        const double Half[]={Size.X*.5,Size.Y*.5,Size.Z*.5};
        const double B=std::min(.9*std::min({Half[0],Half[1],Half[2]}),Bevel);
        for (int I=0;I<3;++I)
        {
            const int J=(I+1)%3,K=(I+2)%3;
            const V L=Axes[K]*(Half[K]-B);
            for (int S:{-1,1})
            {
                const V N=Axes[I]*S;
                Face(P+N*Half[I],Axes[J]*(Half[J]-B),L,N,M);
                if (!B) continue;
                for (int H:{-1,1})
                {
                    const V A=Axes[J]*H;
                    Face(P+N*(Half[I]-B*.5)+A*(Half[J]-B*.5),(N-A)*(B*.5),L,(N+A).Unit(),M);
                    if (I) continue;
                    for (int D:{-1,1})
                    {
                        const V C=Axes[K]*D, Corner=P+N*(Half[I]-B)+A*(Half[J]-B)+L*D,Normal=(N+A+C).Unit();
                        const auto T=Put(Corner+N*B,Normal,M);
                        Put(Corner+A*B,Normal,M);
                        Put(Corner+C*B,Normal,M);
                        Tri(T,T+1,T+2);
                    }
                }
            }
        }
    }
    // Последовательно переносим нормаль к оси шланга. Кольца общие,
    // при перегибе на вертикальном участке не происходит разворота шва.
    void Pipe(const std::vector<V>& Path,double R,Coat M,int Sides=8,bool Caps=true)
    {
        V U{};
        for (std::size_t I=0;I<Path.size();++I)
        {
            const V P=Path[I];
            const V Dir=(Path[std::min(I+1,Path.size()-1)]-Path[I-(I>0)]).Unit();
            if (!I) U=std::abs(Dir.Z)<.8 ? AxisZ:AxisX;
            U=(U-Dir*Dir.Dot(U)).Unit();
            const V W=Dir.Cross(U);
            const auto Radial=[&](int K){return U*std::cos(Circle*K/Sides)+W*std::sin(Circle*K/Sides);};
            const Index First=Index(Mesh.Vertices.size());
            for(int K=0;K<Sides;++K)
            {
                const V N=Radial(K);
                Put(P+N*R,N,M);
            }
            if (I) for(int K=0;K<Sides;++K)
            {
                const Index A=First+K,C=First+(K+1)%Sides;
                Tri(A-Sides,C-Sides,C); Tri(A-Sides,C,A);
            }
        }
        if (!Caps) return;
        // Отдельные вершины на торце сохраняют жёсткую кромку.
        const Index Last=Index(Mesh.Vertices.size()-Sides),First=Last-Index((Path.size()-1)*Sides);
        for (Index Start:{First,Last})
        {
            const V N=(Start==First ? Path[0]-Path[1]:Path.back()-Path[Path.size()-2]).Unit();
            const V D=World(N);
            const Index Offset=Index(Mesh.Vertices.size());
            for(int K=0;K<Sides;++K)
            {
                auto Vtx=Mesh.Vertices[Start+K];
                Vtx.Normal[0]=float(D.X); Vtx.Normal[1]=float(D.Y); Vtx.Normal[2]=float(D.Z);
                Mesh.Vertices.push_back(Vtx);
                if(K>1) Tri(Offset,Offset+K-1,Offset+K);
            }
        }
    }
    void Rod(V A,V B,double R,Coat M,int N=12) { Pipe({A,B},R,M,N); }
    void Round(V P,double R,double Height,Coat M,int N=16) { Rod(P,P+AxisZ*Height,R,M,N); }
    void Cable(V A,V B,V C,V D,double R,Coat M=Rubber,int Steps=16)
    {
        std::vector<V> Curve;
        for (int K=0;K<=Steps;++K)
        {
            const double T=double(K)/Steps,H=1.-T;
            Curve.push_back(A*(H*H*H)+B*(3.*T*H*H)+C*(3.*T*T*H)+D*(T*T*T));
        }
        Pipe(Curve,R,M,7,false);
    }
    void Coil(V P,double Radius,double Turns,double Rise,double Wire,Coat M)
    {
        std::vector<V> Path;
        const int Steps=int(Turns*32);
        for (int K=0;K<=Steps;++K)
        {
            const double A=Circle*Turns*K/Steps;
            Path.push_back(P+V{Radius*std::cos(A),Rise*A/Circle,Radius*std::sin(A)});
        }
        Pipe(Path,Wire,M,8,false);
    }
    // Сквозная расточка. Компактная геометрия для дисков, головок и корпуса катушки.
    void Ring(V A,V B,double Outer,double Inner,Coat M,int Sides=24)
    {
        const V N=(B-A).Unit(),U=N.Cross(std::abs(N.Z)>.8 ? AxisY:AxisZ).Unit(),W=N.Cross(U);
        for (int I=0;I<Sides;++I)
        {
            const double T=Circle*(I+.5)/Sides;
            const V R=U*std::cos(T)+W*std::sin(T),L=W*std::cos(T)-U*std::sin(T);
            const double C=std::cos(Circle*.5/Sides),S=std::sin(Circle*.5/Sides);
            for (double D:{Outer,Inner})
                Face((A+B)*.5+R*(D*C),L*(D*S),(B-A)*.5,D==Outer ? R : R*(-1.),M);
            for (V P:{A,B})
            {
                const V Side=P.Dot(N)==A.Dot(N) ? N*(-1.):N;
                const Index J=Put(P+(R*C-L*S)*Inner,Side,M);
                Put(P+(R*C+L*S)*Inner,Side,M);
                Put(P+(R*C+L*S)*Outer,Side,M);
                Put(P+(R*C-L*S)*Outer,Side,M);
                Tri(J,J+1,J+2); Tri(J,J+2,J+3);
            }
        }
    }

    void Gauge(V P,double R)
    {
        Rod(P,P+AxisY*4.,R,Iron,24);
        Rod(P+AxisY*4.,P+AxisY*4.4,R*.87,Label,24);
        Ring(P+AxisY*4.,P+AxisY*5.,R,R*.84,Polished);
        for (int I=0;I<13;++I)
        {
            const double A=Circle*(.875-I/16.);
            const V N{std::cos(A),0,std::sin(A)};
            Rod(P+AxisY*4.44+N*(R*.60),P+AxisY*4.44+N*(R*.77),.09,I>=10?Enamel:Black,5);
        }
        const V Tip=P+AxisY*4.59;
        Rod(Tip,Tip+V{-.19*R,0,.60*R},.13,Enamel,6);
        Rod(Tip,Tip+AxisY*.2,.46,Iron,8);
    }
    // Подвесной барабан со спиралью и штуцерами. Конец шланга
    // опускается к полу, второй подходит к крану на питающей трубе.
    void Reel(V P,Coat Hose)
    {
        Box(P-AxisY*2.,{13,10,47},Iron,.8);
        Rod(P,P+AxisY*21.,5.,Steel);
        for (double D:{2.,16.})
        {
            const V Q=P+AxisY*D;
            Ring(Q,Q+AxisY*1.2,26,22,Enamel,32);
            for (int I=0;I<5;++I)
            {
                const double A=Circle*I/5;
                Rod(Q+AxisY*.56,Q+V{23*std::sin(A),.56,23*std::cos(A)},1.32,Enamel,8);
            }
        }
        Rod(P+AxisY*2.5,P+AxisY*16.,18.7,Black,24);
        Coil(P+AxisY*4.,20.1,5.,2.15,1.,Hose);
        Rod(P+AxisY*16.,P+AxisY*19.,7.,Enamel,20);
        Rod(P+AxisY*19.,P+AxisY*22.,2.8,Brass,8);
        for(int I=0;I<5;++I)
        {
            const double A=I*Circle/5;
            const V Bolt=P+V{5.*std::sin(A),19.,5.*std::cos(A)};
            Rod(Bolt,Bolt+AxisY*.8,.65,Polished,6);
        }
        const V Feed=P+V{20.1,4,0}, End=P+V{20.1,14.75,0};
        Cable(Feed,Feed+V{0,-2,23},P+V{24,-2,30},P+V{14,-2,49},1.,Hose);
        Rod(P+V{14,-2,48},P+V{14,-2,59},1.6,Brass,8);
        Cable(End,End+V{0,1,-38},P+V{26,17,-61},P+V{28,24,-106},1.,Hose);
        const V Floor{P.X+14,P.Y+37,1.04};
        Cable(P+V{28,24,-106},P+V{30,27,-142},Floor+V{12,-5,0},Floor,1.,Hose);
        Cable(Floor,Floor+V{-60,28,0},Floor+V{-111,12,0},Floor+V{-66,4,0},1.,Hose,22);
        Cable(Floor+V{-66,4,0},Floor+V{-23,-3,0},Floor+V{7,38,0},Floor+V{-83,39,0},1.,Hose,22);
        Rod(Floor+V{-83,39,.29},Floor+V{-92,39,.29},1.32,Brass,10);
        Rod(Floor+V{-90,39,.29},Floor+V{-96,39,.29},1.05,Polished,8);
    }

    void Electrics()
    {
        // Лицевая панель старого щита на стене у красной двери.
        Box({-63,25.4,206},{35.6,2.2,28},Black,.65);
        for(int I=0;I<6;++I)
        {
            const double X=-76.5+5.4*I;
            Box({X,27.3,206},{5.,3.7,17.3},I<2 ? Coat{0xa29982}:Label,.28);
            Box({X,29.3,205.8},{3.8,.56,6.6},Iron);
            Box({X,30.,I==3 ? 204.:207.6},{3.9,2.05,3.2},I<2 ? Enamel:Blue,.24);
            Box({X,29.22,211.7},{3.8,.23,1.},{0x515859});
            for(double H:{199.,213.})
                Rod({X,29.,H},{X,29.46,H},.61,Steel,6);
        }
        for(double X:{-79.,-47.}) for(double H:{194.,218.})
            Rod({X,26.4,H},{X,27.1,H},.73,Polished,6);
        Box({-63,26.8,194.5},{24,.41,3.1},Label);
        for(int I=0;I<6;++I) Box({-73.+4*I,27.08,194.5},{2.3,.2,.81},Grey);
        // Силовая магистраль за вывеской и отводы вдоль водопроводных труб.
        for (int I=0;I<2;++I)
        {
            const double H=329+I*6;
            Rod({-729,5,H},{387,5,H},1.45,I ? Grey:Iron,10);
            for (int J=-6;J<=3;++J)
            {
                const double X=J*110.;
                Box({X,2.1,H},{8,5,5},Iron);
                Rod({X-1.5,5,H},{X+1.5,5,H},1.95,Steel,10);
            }
            const V A{-74.+I*21,11,234};
            Cable(A,A+AxisZ*42.,{A.X,5,H},{A.X+(I ? 25. : -25.),5,H},1.45);
            Rod(A,A+AxisZ*5.,2.3,Steel,8);
        }
        for(double X:{-483.,-64.,195.,346.})
        {
            Box({X,5,331.5},{14,10,15},Black,.75);
            Box({X,10,331.5},{13,1.1,14},Grey,.32);
            for(double S:{-1.,1.})
                Rod({X+4.7*S,10.5,331.5},{X+4.7*S,11.5,331.5},.61,Polished,6);
        }
        Cable({-483,9,324},{-480,15,283},{-153,17,299},{-64,9,324},1.);
        // Запорный вентиль, фильтр и манометр над катушкой.
        Reel({236,9,157},{0xc76926,.62f,.01f});
        Rod({250,7,214},{250,7,332},1.05,Steel);
        Rod({250,7,216},{250,7,238},3.,Blue);
        for(double H:{219.,234.,265.,322.})
        {
            Rod({250,7,H},{250,7,H+2},3.4,H<235 ? Brass:Steel);
            if(H>235) Box({250,3,H+1},{5,7,3},Iron);
        }
        Gauge({250,8,228},6.);
        Rod({250,7,246},{250,19,246},1.5,Brass);
        Ring({250,17,246},{250,19,246},6.3,5.1,Enamel);
        Rod({244,18,246},{256,18,246},.79,Enamel,8);
        // Розетки справа от катушки. Защитная откидная крышка.
        Box({123,4,119},{26,8,14},Grey,.9);
        for(double X:{116.8,129.2})
        {
            Rod({X,8,119},{X,10,119},5.2,Label,20);
            Rod({X,10,119},{X,10.5,119},4.15,Black,16);
            for(double D:{-1.5,1.5}) Rod({X+D,10.48,119},{X+D,10.9,119},.74,Dark,8);
        }
        Box({123,9,126},{27,5,1.6},Teal,.32);
        Rod({123,3.5,1},{123,3.5,114},1.16,Iron);
        for(double H:{12.,92.}) Box({123,3,H},{4.3,6,2.5},Steel);
    }

    // Передвижной горизонтальный ресивер с манометрами, ремнём и
    // двухцилиндровой головкой. Плоскость стены X=1000.
    void Compressor()
    {
        Base={926,-725,0}; Along=AxisY;
        constexpr Coat Tank{0x9f3828,.39f,.09f};
        for(double S:{-1.,1.})
        {
            Rod({-41,S*12,10},{-41,S*22,10},10.,Rubber,24);
            Rod({-41,S*22,10},{-41,S*23,10},6.,Grey,18);
            Rod({-41,S*23,10},{-41,S*24,10},2.,Iron,6);
            Box({35,10*S,8.},{9,5,12},Black,.7);
            Round({35,10*S,0},4.8,3.5,Rubber);
            Box({-41,10*S,14},{6,4,14},Iron,.4);
        }
        Rod({-41,-20,10},{-41,20,10},2.,Iron);
        Rod({-46,0,33},{46,0,33},21.,Tank,32);
        for(double S:{-1.,1.})
        {
            for(int I=0;I<5;++I)
            {
                const double X=(46+1.9*I)*S;
                Rod({X,0,33},{X+S*2.,0,33},20.8-.53*I*I,Tank,32);
            }
            Rod({S*55,0,33},{S*57,0,33},4.,Iron,8);
            Rod({S*39,0,33},{S*40,0,33},21.24,Oxide,32);
            Rod({S*24,0,33},{S*28,0,33},21.46,Iron,32);
        }
        Box({-6,0,54.3},{68,29,3.3},Iron,.68);
        Box({-7,20.9,33},{24,.6,7.7},Label);
        Box({-7,21.3,34.5},{21,.3,2.2},Enamel);
        for(int I=0;I<8;++I) Box({-16.+I*2.4,21.3,31},{1.6,.3,1.8},Black);
        for(int I=0;I<32;++I)
        {
            const double X=-42.+82.*UnitNoise(),A=(UnitNoise()-.5)*1.6;
            const V P{X,21.06*std::cos(A),33.+21.06*std::sin(A)};
            const double Radius=.1+.17*UnitNoise();
            Rod(P,P+AxisX*(.4+UnitNoise()*2.2),Radius,I%4 ? Oxide:Steel,5);
        }
        // Электродвигатель, вентилятор и клеммная коробка.
        Rod({-22,-13,67},{-22,12,67},11.,Black,22);
        for(int I=0;I<16;++I)
        {
            const double A=Circle*I/16;
            const V Q{-22+11*std::cos(A),-11,67+11*std::sin(A)};
            Rod(Q,Q+AxisY*20,.64,Iron,6);
        }
        Box({-22,0,78},{12,13,6},Black,1.);
        Rod({-22,12,67},{-22,16,67},10.,Blue,22);
        for(int I=0;I<9;++I)
        {
            const double X=(I-4)*1.8,H=std::sqrt(74-X*X);
            Box({-22+X,16.,67},{.81,1.,H*1.7},Dark);
        }
        for(double X:{5.,19.})
        {
            Box({X,0,60.5},{13,17,10},Grey,.7);
            Round({X,0,64.},5.3,18.,Black);
            for(int I=0;I<9;++I)
                Round({X,0,65.+1.8*I},6.65,.74,I%3?Iron:Steel,14);
            Round({X,0,81},6.5,2.6,Steel,12);
            for(double S:{-1.,1.}) Round({X+3.5*S,2,83.6},.85,.94,Iron,6);
        }
        Rod({12.,-19.,64},{12.,10.,64},4.,Steel);
        Ring({12.,-19.,64},{12.,-15.,64},17.,14.,Iron);
        for (int I=0;I<6;++I)
        {
            const double A=Circle*I/6;
            Rod({12,-17,64},{12+15*std::cos(A),-17,64+15*std::sin(A)},1.,Iron);
        }
        Rod({-22,-19,67},{-22,-14,67},5.,Iron);
        for(double S:{-1.,1.}) Rod({-22,-17,67+S*5},{9,-17,64+S*17},1.,Rubber,8);
        Cable({5,0,83},{5,0,92},{38,-7,96},{38,-7,53},1.1,Brass);
        Rod({37,0,52},{37,0,70},2.3,Brass,8);
        Box({37,0,70},{13,10,12},Black,.85);
        Round({37,0,76},3.,3.45,Enamel);
        Rod({37,0,61},{37,8,61},1.9,Brass);
        Gauge({37,7,61},5.8);
        for(double S:{-1.,1.})
            Cable({46,11*S,47},{72,15*S,54},{71,15*S,58},{72,15*S,87},1.7,Tank);
        Rod({72,-16,87},{72,16,87},2.1,Rubber);
        Cable({-23,0,79},{-74,18,73},{-42,28,2},{-66,21,1.},.94);
        Cable({-66,21,1},{-115,6,1},{-82,-32,1},{-89,-71,1},.94);
    }

    // Подкатной домкрат возле тумбы с выдвижными ящиками.
    void Jack()
    {
        Base={-545,-825,0}; Along=V{.985599,.169098,0}.Unit();
        for(double X:{-30.,32.}) for(double S:{-1.,1.})
        {
            const V P{X,12*S,5.1};
            Rod(P-AxisY*(2.*S),P+AxisY*(2.5*S),5.,Iron,18);
            Rod(P+AxisY*(2.5*S),P+AxisY*(2.95*S),2.6,Steel);
            Rod(P+AxisY*(2.94*S),P+AxisY*(3.5*S),1.15,Black,6);
        }
        for(double S:{-1.,1.})
        {
            Box({0,9*S,8.},{72,2.,9.6},Enamel,.7);
            Box({-18,9*S,14.},{35,2.,5.},Enamel,.32);
            for(double X:{-28.,-9.,12.,26.})
            {
                const V P{X,10*S,11};
                Rod(P,P+AxisY*(1.1*S),1.28,Steel,6);
            }
            Rod({-6,5*S,11},{26,5*S,21},3.2,Enamel,8);
        }
        Box({-30,0,9.},{11,17,6},Black,.34);
        Rod({-29,0,10},{-5,0,11},4.2,Steel);
        Rod({-13,0,11},{14,0,17},1.84,Polished);
        Round({26,0,19.},5.,4.,Iron);
        Round({26,0,23.},7.1,1.46,Steel);
        Round({26,0,24.46},6.4,1.,Rubber);
        const V A{-31,0,10},D=V{-.23,0,1}.Unit();
        Rod(A,A+D*24,3.35,Enamel);
        Rod(A+D*24,A+D*103,1.64,Steel);
        Rod(A+D*63,A+D*90,2.2,Rubber);
        Rod(A+D*103-AxisY*13,A+D*103+AxisY*13,1.8,Black);
        for(double S:{-1.,1.}) Rod(A+D*103+AxisY*(S*4.),A+D*103+AxisY*(S*14.),2.29,Enamel);
    }

    // Выдувной корпус, мерные риски, рельеф дна, сквозная рукоятка и
    // зубчатая крышка с отдельным отрывным кольцом.
    void Can(V P,Coat Paint,Coat Accent)
    {
        Box(P+AxisZ*11.9,{18,12,23.8},Paint,1.82);
        Box(P+AxisZ*1.,{17.65,11.67,2.},Paint,.55);
        for(int I=-2;I<=2;++I)
            Box(P+V{I*3.,5.93,3.36},{2.24,.62,1.43},Paint,.22);
        for(int I=0;I<9;++I)
            Box(P+V{7.28,5.79,6.+1.61*I},{I%2 ? 1.2 : 1.87,.59,.21},Paint);
        Box(P+V{-.73,6.,12.6},{12.19,.21,14.12},Label,.08);
        Box(P+V{-.73,6.1,15.83},{11.81,.11,7.14},Accent);
        Box(P+V{-.73,6.11,11.5},{11.81,.11,.92},Black);
        Box(P+V{2.1,6.12,7.3},{5.,.13,2.44},Grey);
        for(int I=0;I<10;++I)
            Box(P+V{-6.+.44*I,6.12,7.34},{I%3 ? .16 : .32,.11,2.21},Black);
        for(int I=0;I<2;++I)
            Box(P+V{-1.-.6*I,6.12,10.27-.66*I},{10.24-I*1.2,.11,.32},Grey);
        // Пиктограмма на этикетке повторяется на канистрах разных сортов.
        const V Drop=P+V{-3.55,6.23,15.};
        Rod(Drop-AxisY*.1,Drop,1.54,Label,14);
        const auto K=Put(Drop+V{-1.3,.03,.78},AxisY,Label);
        Put(Drop+V{1.3,.03,.78},AxisY,Label);
        Put(Drop+V{0,.03,3.96},AxisY,Label);
        Tri(K,K+1,K+2);
        for(int I=0;I<3;++I)
            Box(P+V{1.84-.41*I,6.18,16.78-1.22*I},{5.35-.71*I,.11,I?.39:.81},Label);
        Pipe({P+V{-1.26,0,22.},P+V{-1.18,0,25.77},P+V{.4,0,27.21},
              P+V{5.,0,27.43},P+V{6.32,0,26.26},P+V{6.38,0,22.}},1.18,Paint,10);
        Round(P+V{-5,0,23.31},2.04,1.83,Paint);
        Round(P+V{-5,0,24.54},2.42,.56,Black);
        Round(P+V{-5,0,25.16},2.43,2.22,Black);
        for(int I=0;I<14;++I)
        {
            const double A=Circle*I/14;
            Box(P+V{-5+2.41*std::cos(A),2.41*std::sin(A),26.24},{.29,.32,1.85},Rubber,0.,A);
        }
    }
    void Tools(V P)
    {
        // Штампованный поддон, головки в кассете и трещотка с резиновой рукояткой.
        Box(P+AxisZ*.5,{53,31,1.},Teal,.3);
        for (double S:{-1.,1.})
        {
            Box(P+V{0,15*S,2.1},{53,1,3.8},Teal,.3);
            Box(P+V{26*S,0,2.1},{1,29,3.8},Teal,.3);
        }
        Box(P+V{0,-7,1.7},{49,9,1.4},Dark,.23);
        for(int I=0;I<11;++I)
        {
            const double R=.97+I*.107;
            const V A=P+V{-21.+I*4.15,-7.,2.4};
            Ring(A,A+AxisZ*(2.8+R),R,R*.66,Polished,10);
            Round(A,R*.65,1.95,Black,8);
        }
        const V A=P+V{-18,4.,2.82},D={.99,.14,0};
        Round(A-AxisZ*1.8,2.9,3.6,Polished,18);
        Round(A+AxisZ*1.8,1.8,.92,Black,12);
        Rod(A,A+D*31.,1.,Polished);
        Rod(A+D*23.,A+D*40.,1.78,Enamel);
        for (int I=0;I<6;++I) Rod(A+D*(25.+I*2.),A+D*(25.72+I*2.),1.82,Rubber,10);
    }
    void Rotor(V P)
    {
        Ring(P,P+AxisZ*.9,14.2,6.5,Steel,36);
        Ring(P+AxisZ*1.86,P+AxisZ*2.8,14.2,6.5,Steel,36);
        for(int I=0;I<32;++I)
        {
            const double A=I*Circle/32;
            Box(P+V{11*std::cos(A),11*std::sin(A),1.37},{5.8,.5,1.1},Oxide,0,A);
        }
        Ring(P+AxisZ*2.8,P+AxisZ*3.1,14.2,13.63,Oxide,36);
        Ring(P+AxisZ*2.8,P+AxisZ*5.8,7.8,3.35,Iron,24);
        for(int I=0;I<4;++I)
        {
            const V A=P+V{4.9*std::cos(I*Circle/4),4.9*std::sin(I*Circle/4),5.76};
            Round(A,1.1,.11,Dark,10);
        }
    }
    // Комбинированный ключ. Ширина зева в сантиметрах задаёт размер
    // 12-гранной головки, угол губок 15°. На штыре висит за кольцо.
    void Spanner(V Pin,double Width,Coat Finish)
    {
        const double S=Width,L=8.1*S+8.;
        const V Eye=Pin-AxisZ*(.51*S-.39),Jaw=Eye-AxisZ*L;
        Rod(Pin-AxisY*5.2,Pin+AxisY*1.7,.39,Steel,7);
        Rod(Pin+AxisY*1.66,Pin+AxisY*2.1,.69,Iron,8);
        constexpr int Steps=24;
        for(int I=0;I<Steps;++I)
        {
            const auto Radial=[](int J)
            {
                const double A=Circle*J/Steps;
                return V{std::cos(A),0.,std::sin(A)};
            };
            const V U=Radial(I),W=Radial(I+1),Out=(U+W).Unit();
            const V A=U*((I%2?.596:.51)*S),B=W*((I%2?.51:.596)*S);
            const V T=AxisY*(S*.207),C=U*(S*.84),D=W*(S*.84);
            Face(Eye+(A+B)*.5,(A-B)*.5,T,(B-A).Cross(AxisY).Unit(),Iron);
            Face(Eye+(C+D)*.5,(C-D)*.5,T,Out,Polished);
            for(double Side:{-1.,1.})
            {
                const V N=AxisY*Side,P=Eye+T*Side;
                const Index K=Put(P+A,N,Finish);
                Put(P+B,N,Finish); Put(P+D,N,Finish); Put(P+C,N,Finish);
                Tri(K,K+1,K+2); Tri(K,K+2,K+3);
            }
        }
        const V Stem=(Eye+Jaw)*.5+AxisZ*(.23*S);
        Box(Stem,{.69*S,.27*S,L-1.82*S},Finish,.08*S);
        Box(Stem+AxisY*(.136*S),{.39*S,.047*S,L-3.9*S},Steel,.018*S);
        const V U{.965926,0,.258819},H{-U.Z,0,U.X};
        // Непрерывный переход от шейки к лапкам. Внутренняя плоскость
        // каждой губки параллельна ответной, снаружи снята фаска.
        struct Row { double Z,Inner,Outer; };
        constexpr Row Shape[]={{1.44,0,.49},{1.03,0,.61},{.75,0,.91},{.57,0,1.01},
            {.45,.4,1.05},{.31,.51,1.06},{-.28,.51,1.01},{-.67,.51,.84},{-.91,.51,.63}};
        for(double Side:{-1.,1.})
        {
            const auto Profile=[&](Row R)
            {
                const V A=Jaw+H*(R.Z*S)+U*(R.Inner*S*Side),B=Jaw+H*(R.Z*S)+U*(R.Outer*S*Side);
                const V T=AxisY*(S*.176),F=U*(.073*S*Side);
                return std::array<V,6>{A-T,B-F-T,B-T*.57,B+T*.57,B-F+T,A+T};
            };
            for(std::size_t I=1;I<std::size(Shape);++I)
            {
                const auto A=Profile(Shape[I-1]),B=Profile(Shape[I]);
                for(int K=0;K<6;++K)
                {
                    if (K==5 && Shape[I].Inner==0.) continue;
                    const int J=(K+1)%6;
                    const V N=(B[K]-A[K]).Cross(A[J]-A[K]).Unit()*Side;
                    const Coat M=K==0 || K==4 ? Finish:Polished;
                    const Index Id=Put(A[K],N,M);
                    Put(A[J],N,M); Put(B[J],N,M); Put(B[K],N,M);
                    Tri(Id,Id+1,Id+2); Tri(Id,Id+2,Id+3);
                }
            }
            for(const int I:{0,int(std::size(Shape))-1})
            {
                const Index First=Index(Mesh.Vertices.size());
                for(V Q:Profile(Shape[I])) Put(Q,I ? H*(-1.):H,Finish);
                for(int K=1;K<=4;++K) Tri(First,First+K,First+K+1);
            }
        }
    }
    // Западная кирпичная стена. Ключ опирается под плечами вилки на пару
    // стальных штырей. Губки параллельны друг другу и наклонены к рукоятке.
    void WallSpanner(V Jaw,double S,Coat Finish)
    {
        const V Eye=Jaw-AxisZ*(8.6*S+9.);
        const V U{.965925826,0,.258819045},H{-U.Z,0,U.X};
        // Шесть граней внутри кольца, двенадцать снаружи. Соседние
        // сечения делят вершины, на границах торцов нормаль разрывается.
        const V T=AxisY*(.19*S);
        const Index BaseRing=Index(Mesh.Vertices.size());
        for(int I=0;I<12;++I)
        {
            const V D{std::cos(I*Circle/12.),0,std::sin(I*Circle/12.)};
            const V Inner=Eye+D*((I%2 ? .5 : .577350269)*S),Outer=Eye+D*(.82*S);
            for(double K:{-1.,1.})
            {
                Put(Inner+T*K,AxisY*K,Finish); Put(Outer+T*K,AxisY*K,Finish);
                Put(Inner+T*K,D*(-1.),Iron); Put(Outer+T*K,D,Polished);
            }
        }
        for(int I=0;I<12;++I)
        {
            const Index A=BaseRing+8*I,B=BaseRing+8*((I+1)%12);
            for(Index K:{0,4,2,3})
            {
                const Index L=K==0 || K==4 ? K+1 : K+4;
                Tri(A+K,B+K,B+L); Tri(A+K,B+L,A+L);
            }
        }
        const V Stem=(Jaw+Eye)*.5-AxisZ*(.15*S);
        Box(Stem,{.61*S,.26*S,Jaw.Z-Eye.Z-1.67*S},Finish);
        Box(Stem+AxisY*(.13*S),{.36*S,.038*S,Jaw.Z-Eye.Z-3.6*S},Steel);

        struct Station { double Rise,Inside,Outside; };
        constexpr Station Head[]={{-1.35,0,.42},{-.88,0,.72},{-.52,0,.97},{-.34,0,1.02},
                                  {-.23,.38,1.04},{-.11,.5,1.05},{.46,.5,.98},{.85,.5,.73},{.91,.5,.59}};
        for(double Side:{-1.,1.})
        {
            const V Out=U*Side;
            const V J=Jaw-U*(.26*S);
            Index Prior=0;
            for(unsigned I=0;I<std::size(Head);++I)
            {
                const auto [Z,Inner,Outer]=Head[I];
                const V A=J+H*(Z*S)+Out*(Inner*S),B=J+H*(Z*S)+Out*(Outer*S);
                const V Bevel=Out*(.06*S),Depth=AxisY*(.155*S);
                const Index Start=Put(A-Depth,AxisY*(-1.),Finish);
                Put(B-Bevel-Depth,AxisY*(-1.),Finish);
                Put(B-Depth*.55,Out,Polished);
                Put(B+Depth*.55,Out,Polished);
                Put(B-Bevel+Depth,AxisY,Finish);
                Put(A+Depth,AxisY,Finish);
                if(I>0)
                {
                    for(Index K=0;K<5;++K)
                    {
                        Tri(Prior+K,Prior+K+1,Start+K+1);
                        Tri(Prior+K,Start+K+1,Start+K);
                    }
                    if(Inner>0.)
                    {
                        const auto Prev=Head[I-1];
                        const V Last=J+H*(Prev.Rise*S)+Out*(Prev.Inside*S);
                        Face((A+Last)*.5,(A-Last)*.5,Depth,
                             (A-Last).Cross(AxisY).Unit()*Side,Iron);
                    }
                }
                Prior=Start;
                if(I==0 || I+1==std::size(Head))
                {
                    const V N=H*(I ? 1. : -1.);
                    const Index Cap=Put(A-Depth,N,Finish);
                    for (V P:{B-Bevel-Depth,B-Depth*.55,B+Depth*.55,B-Bevel+Depth,A+Depth})
                        Put(P,N,Finish);
                    for(Index K=1;K<5;++K) Tri(Cap,Cap+K,Cap+K+1);
                }
            }
            // Подпираем скос между первыми двумя сечениями, в том числе
            // у двух самых маленьких ключей. Радиус штыря не зависит от S.
            const V A=J+H*(Head[0].Rise*S)+Out*(Head[0].Outside*S);
            const V B=J+H*(Head[1].Rise*S)+Out*(Head[1].Outside*S);
            const V Pin=A+(B-A)*.65+AxisY.Cross(B-A).Unit()*(.33*Side);
            Rod(Pin-AxisY*4.6,Pin+AxisY*1.38,.38,Polished,6);
        }
    }

    void WestBoard()
    {
        Along=AxisY*(-1.);
        Base={-979.5,-696,0};
        // Лицевая плоскость старого щита, 82 × 93 см. Накладной
        // металлический кант, крепёж и нижняя полка под торцевые головки.
        for(double Side:{-1.,1.})
        {
            Box({39.9*Side,.53,168.5},{2.2,1.4,93},Teal);
            Box({0,.53,168.5+45.4*Side},{77.6,1.4,2.2},Teal);
            for(double Z:{125.,212.})
                Rod({39.9*Side,1.16,Z},{39.9*Side,1.98,Z},.87,Steel,6);
        }
        constexpr double Sizes[]={4.6,4.1,3.6,3.2,2.7,2.2};
        for(int I=0;I<6;++I)
            WallSpanner({-31.+12.3*I,4.5,195.-5.1*I},Sizes[I],I%3 ? Polished:Steel);
        Box({0,.59,135.},{74,1.5,7},Iron);
        Box({0,4.6,132.2},{74,7.,1.2},Teal);
        for(int I=0;I<8;++I)
        {
            const V P{-31.+8.*I,4.5,132.8};
            Round(P,2.35-.11*I,5.1-.17*I,Steel,8);
            Round(P+AxisZ*(5.1-.17*I),1.65-.11*I,.15,Dark,6);
        }

        // Плафон у радиоприёмника. Исходные рассеиватели MI_29 выступают
        // на 6,7 см. Скобы огибают их, сохраняя зазор между стеклом и прутьями.
        Base={-832.5,36,185};
        for(double Side:{-1.,1.})
        {
            Box({Side*30.,2.83,0},{2.25,6.1,46.},Iron);
            Box({0,2.83,Side*22.},{57.8,6.1,2.},Grey);
            for(double Z:{-6.65,14.35})
                Box({Side*28.6,5.48,Z},{2.75,4.1,8.2},Label);
            for(double Z:{-20.,20.})
                Rod({Side*30.,5.8,Z},{Side*30.,6.48,Z},.81,Polished,6);
        }
        for(int I=-4;I<=4;++I)
        {
            const double X=6.27*I;
            Pipe({{X,5.5,-22.},{X,8.62,-19.},{X,8.62,19.},{X,5.5,22.}},.31,Steel,5,false);
        }
        for(double Z:{-17.,-8.5,0.,8.5,17.})
            Pipe({{-30,5.55,Z},{-27,9.14,Z},{27,9.14,Z},{30,5.55,Z}},.3,Iron,5,false);
    }

    void Hammer(V P,bool RubberGrip)
    {
        constexpr Coat Timber{0xad7843,.71f,0};
        const Coat Head=RubberGrip ? Black:Iron;
        Rod(P-AxisZ*34.,P+AxisZ*2.72,1.58,RubberGrip?Enamel:Timber,10);
        if(RubberGrip)
        {
            Rod(P-AxisZ*36.,P-AxisZ*21.,1.93,Rubber,12);
            for(int I=0;I<4;++I)
                Round(P-AxisZ*(25.+I*2.6),2.,.55,Black,12);
        }
        Box(P,{10.,4.64,5.68},Head,.52);
        Box(P+AxisZ*2.85,{2.18,2.42,.3},Timber,.08);
        Box(P+AxisZ*3.,{.34,2.3,.22},Iron);
        Rod(P+AxisX*4.8,P+AxisX*7.2,2.32,Head);
        Rod(P+AxisX*7.15,P+AxisX*7.6,2.24,Steel);
        Box(P-AxisX*6.,{3.,2.63,4.1},Head,.59);
        Box(P-AxisX*8.,{1.93,1.14,3.46},Steel,.26);
        for(double Side:{-1.,1.})
        {
            const V Hook=P+V{Side*3.44,0,-3.34};
            Rod(Hook-AxisY*6.,Hook+AxisY*2.52,.55,Steel,8);
            Round(Hook+AxisY*2.52,.51,1.62,Polished,8);
        }
    }
    void Driver(V P,Coat Grip,double Length)
    {
        const V Tip=P-AxisZ*Length;
        Round(Tip,.33,Length+1.,Polished,8);
        Box(Tip-AxisZ*.83,{.84,.28,1.84},Black,.09);
        Round(P,1.96,1.4,Grip);
        Round(P+AxisZ*1.4,1.6,10.95,Rubber,12);
        for(int I=0;I<6;++I)
        {
            const double A=Circle*I/6;
            Round(P+V{1.5*std::cos(A),1.5*std::sin(A),2.},.39,9.4,Grip,6);
        }
        Round(P+AxisZ*12.35,1.74,.96,Grip,12);
        for(double S:{-.95,.95})
            Rod(P+V{S,-4.6,-.46},P+V{S,2.,-.46},.46,Steel,6);
    }
    void Rack(double X)
    {
        const bool East=X>500;
        Box({X-6,33.2,184},{354.,2.47,8.1},Black,.31);
        Box({X-6,34.41,187.3},{354.,.54,.68},Steel);
        for(int I=0;I<9;++I)
        {
            const V Bolt{X-178+43.*I,34.36,184};
            Rod(Bolt,Bolt+AxisY*.68,.72,Polished,6);
        }
        for(int I=0;I<8;++I)
            Spanner({X-86.+12*I,38.,184},(East ? 3.9 : 4.1)-I*.3,I%3 ? Polished:Steel);
        for(int I=0;I<5;++I)
            Spanner({X-167.+13*I,38.,184},2.6+.48*I,I%2 ? Steel:Polished);
        Hammer({X+36.,39.,187.34},East);
        Hammer({X+60.,39.,187.34},!East);
        for(int I=0;I<8;++I)
            Driver({X+84.+9.4*I,38.,184},I<3 ? Enamel : I<6 ? Teal : Amber,24.-I*1.8);
    }

    // Завальцовка донышка и купол с клапаном у открытого аэрозоля.
    // Цветная полоса печатается по окружности корпуса без накладной сетки.
    void Aerosol(V P,Coat Paint,Coat Stripe,bool Capped,double Height)
    {
        constexpr int Count=18;
        const double R=3.25;
        auto Band=[&](double A,double B,double Z,double H,Coat M,double Slope=0.,double EndSlope=0.)
        {
            const Index First=Index(Mesh.Vertices.size());
            for(int I=0;I<Count;++I)
            {
                const double T=I*Circle/Count;
                const V U{std::sin(T),std::cos(T),0};
                const V N=(U*(H-Z)+AxisZ*(A-B)).Unit();
                Put(P+U*A+AxisZ*(Z+Slope*U.X),N,M);
                Put(P+U*B+AxisZ*(H+EndSlope*U.X),N,M);
            }
            for(int I=0;I<Count;++I)
            {
                const Index K=First+2*I,J=First+2*((I+1)%Count);
                Tri(K,J,K+1); Tri(J,J+1,K+1);
            }
        };
        Round(P,3.34,.42,Steel,Count);
        Band(R,R,.42,2.1,Paint);
        Band(R,R,2.1,2.57,Label);
        Band(R,R,2.57,Height-7.,Paint,0,1.3);
        Band(R,R,Height-7.,Height-3.7,Stripe,1.3,1.3);
        Band(R,R,Height-3.7,Height-3.2,Label,1.3,1.3);
        Band(R,R,Height-3.2,Height,Paint,1.3,0);
        Round(P+AxisZ*Height,3.34,.36,Steel,Count);
        if(Capped)
        {
            Round(P+AxisZ*(Height+.36),3.27,4.38,Stripe,Count);
            Round(P+AxisZ*(Height+4.74),3.09,.21,Stripe,Count);
            return;
        }
        Band(R,2.65,Height+.36,Height+1.13,Steel);
        Band(2.65,1.31,Height+1.13,Height+1.64,Polished);
        Round(P+AxisZ*(Height+1.64),1.45,.42,Steel,Count);
        Round(P+AxisZ*(Height+2.),.64,1.,Grey,8);
        Round(P+AxisZ*(Height+2.81),1.06,1.56,Label,10);
        const V Tip=P+V{0.,.81,Height+3.6};
        Rod(Tip,Tip+AxisY*.38,.31,Dark,6);
    }

    void Bench(double X)
    {
        Rack(X);
        Aerosol({X-47,87,99.51},Blue,Amber,false,17.4);
        Aerosol({X-39,86,99.51},Blue,Enamel,true,14.);
        Aerosol({X-28,92,99.51},Iron,Enamel,true,14.);
        Aerosol({X+13,71,99.51},Label,Black,true,18.);
        Aerosol({X+21,73,99.51},Enamel,Black,false,18.);
        Aerosol({X+37,93,99.51},Blue,Amber,false,17.4);
        Tools({X-94,99,99.6});
        Rotor({X+96,105,99.6});
        for(int I=0;I<4;++I)
        {
            const V P{X+86.+4.8*I,80+UnitNoise()*7,99.65};
            Round(P,1.07,2.9,Steel,8);
            Round(P+AxisZ*2.9,1.4,1.34,Polished,6);
        }
        for(int I=0;I<3;++I)
            Can({X-148.+I*20,57.+UnitNoise()*8.,99.6},I ? Teal:Amber,I==2 ? Enamel:Blue);
        for(int I=0;I<10;++I)
        {
            const V P{X+121.+I*4.,74.+UnitNoise()*8.,99.6};
            const double Angle=UnitNoise()*Circle;
            Rod(P+AxisZ*.4,P+AxisZ*.4+V{6.*std::cos(Angle),6.*std::sin(Angle),0},.35,Steel,7);
        }
        // Удлинитель под полкой и второй ряд торцевых головок.
        Box({X,42,244.6},{173,13,5},Iron,.8);
        for (double D:{-1.,1.}) Box({X+58*D,42,250},{3,4,9},Steel);
        Box({X,42,241.8},{167,9,2.4},Label,.62);
        for(int I=0;I<16;++I)
        {
            const V P{X-29.+3.8*I,40,132.4};
            Rod(P,P+AxisY*6,1.41,Steel,10);
            Rod(P+AxisY*6,P+AxisY*6.3,.98,Dark,6);
        }
        Box({X,35.7,132.4},{62,10,4},Black,.3);
    }
    void Cart()
    {
        Base={-59,889,0}; Along=V{-.996,-.089,0}.Unit();
        for (double X:{-35.,35.}) for(double Y:{-17.,17.})
        {
            Rod({X,Y-2,5},{X,Y+2,5},5.,Rubber,18);
            Rod({X,Y-2.5,5},{X,Y+2.5,5},2.2,Steel);
            Box({X,Y,48},{3.,3.,77},Teal,.48);
            Round({X,Y,8.},2.2,6.,Iron);
        }
        for(double H:{12.,47.,84.})
        {
            Box({0,0,H},{74,38,2.},Teal,.4);
            for(double S:{-1.,1.})
            {
                Box({0,18*S,H+3},{74,2,5},Teal,.24);
                Box({36*S,0,H+3},{2,35,5},Teal,.24);
            }
        }
        for(int I=0;I<3;++I) Can({-22.+I*21,0,13},I==2?Enamel:Iron,I ? Blue:Amber);
        Rotor({12,0,48});
        Rotor({15,0,53.85});
        Tools({0,0,85});
        Rod({-46,-13,85},{-46,13,85},1.42,Rubber);
        for(double S:{-1.,1.}) Rod({-46,S*13,85},{-35,S*13,85},1.1,Polished);
    }

    // Отвод талой воды вдоль края ремонтного места. Ни одна деталь
    // не возвышается над бетоном выше ближайшей к полу камеры.
    void Drain()
    {
        Base={-24,-249,0}; Along=AxisX;
        Box({0,0,.09},{450.,19.,.12},Iron);
        Box({0,0,.17},{449.,16.6,.1},Dark);
        for(int I=0;I<5;++I)
        {
            const double X=89.7*(I-2);
            for(double S:{-1.,1.})
            {
                Box({X,7.8*S,.36},{89.4,1.42,.47},Steel,.12);
                Box({X+43.4*S,0,.36},{2.38,15.4,.47},Iron,.12);
                for(double D:{-1.,1.})
                    Round({X+43.4*S,5.1*D,.59},.74,.2,I==2 ? Oxide : Black,6);
            }
            for(int K=-12;K<=12;++K)
                Box({X+3.36*K,0,.35},{1.49,14.5,.42},UnitNoise()<.19 ? Oxide:Iron,.12);
            for(int K=0;K<18;++K)
            {
                const double R=.14+.39*UnitNoise(),D=K%2 ? 1. : -1.;
                const double Angle=UnitNoise()*Circle;
                Box({X-39+UnitNoise()*78,D*(9.65+UnitNoise()*3),R*.46},
                    {R*1.6,R,R*.86},K%3 ? Coat{0x847967,.93f,0}:Iron,0,Angle);
            }
        }
    }
    void Gate()
    {
        Base={-849,442,0}; Along=AxisY*(-1.);
        for (double S:{-1.,1.})
        {
            Box({S*224,1.6,310},{6.3,4.,272},Iron,.42);
            for (int J=0;J<7;++J)
                Rod({S*224,3.,194.+J*37},{S*224,4.7,194.+J*37},1.23,Steel,6);
            for (int J=0;J<7;++J)
                Box({S*235,16.2,15.+J*17},{17.,1.,9.},J%2 ? Amber:Black);
        }
        Rod({-28,14,171},{28,14,171},1.31,Iron);
        for (double S:{-1.,1.})
        {
            Rod({S*28,6,171},{S*28,14,171},1.31,Iron);
            Box({S*28,9.,171},{6.,1.8,5.8},Steel,.32);
        }
        // Цепной привод на правой стойке, монтажная пластина и кнопка.
        Box({236,16.,268},{18,5,31},Grey,.6);
        Ring({236,18,272},{236,23,272},8.,4.,Iron);
        for(double S:{-1.,1.})
        {
            Rod({236+S*6,22,136},{236+S*6,22,272},.55,Black);
            for(int J=0;J<39;++J) Round({236+6*S,22,136.+3.46*J},.81,1.61,Steel,6);
        }
        Cable({230,22,136},{230,22,126},{242,22,126},{242,22,136},.7,Black);
    }

    // Обечайка со стикером закрывает плоскую этикетку исходной модели.
    // Наклейка огибает цилиндр и не проваливается в его грани в центре.
    void Extinguisher()
    {
        constexpr Coat Scarlet{0xb43b2b,.41f,.09f};
        auto Band=[&](double Z,double Height,double Span,double Radius,Coat M)
        {
            for(int I=-5;I<5;++I)
            {
                const double A=Span*I*.2,B=Span*(I+1)*.2;
                const V L{std::sin(A),std::cos(A),0},R{std::sin(B),std::cos(B),0};
                const V U=L*Radius+AxisZ*Z,W=R*Radius+AxisZ*Z;
                const Index K=Put(U,L,M);
                Put(W,R,M); Put(W+AxisZ*Height,R,M); Put(U+AxisZ*Height,L,M);
                Tri(K,K+1,K+2); Tri(K,K+2,K+3);
            }
        };
        Band(23.7,22.9,.54,13.37,Label);
        Band(41.4,4.6,.49,13.48,Scarlet);
        Band(25,2.3,.48,13.48,Black);
        for(int I=0;I<6;++I)
            Band(28.9+I*1.14,.61,.38-(I%3)*.06,13.48,Grey);
        for(double X:{-3.,0.,3.}) Box({X,13.27,38.5},{2.1,.63,3.11},Oxide);
        Round({0,0,0},12.43,3.5,Rubber,24);
        Round({0,0,59},12.29,1.6,Scarlet,24);
        Round({0,0,66},6.,2.3,Iron);
        Rod({0,0,70},{-12,0,75},1.47,Black,8);
        Rod({1,0,71.5},{-10,0,77.4},1.28,Scarlet,8);
        Rod({0,2,70.5},{0,5.1,70.5},2.65,Brass);
        Rod({0,5,70.5},{0,5.3,70.5},2.19,Label);
        Rod({0,5.44,70.5},{-.75,5.44,72.},.19,Iron,5);
        Ring({5.,2.6,70},{5,3.2,70},1.72,1.17,Polished,10);
        Rod({6,0,70},{10,0,70},2.1,Brass,8);
        Cable({10,0,70},{20,1,70},{16,0,49},{14.9,0,45},1.13,Black,10);
        Rod({14.9,0,46},{14.,0,35},1.61,Black);
        Round({14.,0,34},2.1,2.1,Rubber);
        Box({12,0,40},{7,4.1,2.6},Scarlet,.43);
    }

    // Полный профиль боковин и продольные канавки протектора на стопке
    // шин у карты, с небольшим сплющиванием в месте опоры на соседнюю шину.
    void Tyres()
    {
        constexpr Coat Sidewall{0x2b2c2c,.7f,0},Tread{0x323235,.78f,0};
        Base={34,-832.2,0}; Along=AxisX;
        constexpr int Steps=56;
        for(int J=0;J<3;++J)
        {
            const double H=12.1+21.9*J;
            auto Strip=[&](double R,double Z,double Q,double T,Coat M)
            {
                const Index First=Index(Mesh.Vertices.size());
                for(int I=0;I<Steps;++I)
                {
                    const double A=I*Circle/Steps+.18*J;
                    const V Radial{std::cos(A),std::sin(A),0};
                    const V N=(Radial*(T-Z)+AxisZ*(R-Q)).Unit();
                    Put(Radial*R+AxisZ*(H+Z),N,M);
                    Put(Radial*Q+AxisZ*(H+T),N,M);
                }
                for(int I=0;I<Steps;++I)
                {
                    const Index A=First+2*I,B=First+2*((I+1)%Steps);
                    Tri(A,B,B+1); Tri(A,B+1,A+1);
                }
            };
            for(double Side:{-1.,1.})
            {
                const double F=Side<0 && !J ? -12.1 : Side*10.95;
                auto Segment=[&](double R,double Z,double Q,double T,Coat M)
                {
                    if(Side>0) Strip(Q,T,R,Z,M); else Strip(R,Z,Q,T,M);
                };
                Segment(19.3,Side*5.,21.,Side*9.,Sidewall);
                Segment(21.,Side*9.,24,F,Sidewall);
                Segment(24,F,28.,F,Rubber);
                Segment(28.,F,31.6,Side*9.6,Sidewall);
                Segment(31.6,Side*9.6,33.9,Side*7.7,Sidewall);
                Segment(33.9,Side*7.7,34.46,Side*6.2,Tread);
                Segment(34.46,Side*6.2,34.46,Side*5.2,Tread);
                Segment(34.46,Side*5.2,33.45,Side*5.2,Dark);
                Segment(33.45,Side*5.2,33.45,Side*4.1,Dark);
                Segment(33.45,Side*4.1,34.59,Side*4.1,Dark);
                Segment(34.59,Side*4.1,34.59,Side*1.76,Tread);
                Segment(34.59,Side*1.76,34.08,Side*1.76,Dark);
                Segment(34.08,Side*1.76,34.08,Side*.92,Dark);
                Segment(34.08,Side*.92,34.59,Side*.92,Dark);
            }
            Strip(34.59,-.92,34.59,.92,Tread);
        }
    }

    // Прямоугольная печатная область ковра уже запечена в MI_35.
    // Кромки и кисти выводим за её границы, не меняя UV этой области.
    void Rug(double W,double H)
    {
        constexpr Coat Hem{0x572920,.95f,0},Yarn{0xb8a582,.95f,0};
        Box({0,-1,H*.5},{W+.9,1.7,H+.7},Hem,.32);
        Rod({-W*.5+2,-4,H-1},{W*.5-2,-4,H-1},2.5,{0x664431,.78f,0});
        for(int I=-3;I<=3;++I)
        {
            const double X=I*W*.155;
            Box({X,-4,H+.68},{2.4,5.8,4.4},Iron,.12);
            Rod({X,-7,H-1.5},{X,.54,H-1.5},.57,Steel,8);
            Rod({X,.2,H-1.5},{X,.62,H-1.5},1.32,Brass);
            Rod({X,.6,H-1.5},{X,1.,H-1.5},.75,Iron,6);
        }
        for(double Side:{-1.,1.})
        {
            const double Edge=Side*(W*.5+.25);
            Round({Edge,-.4,0},.74,H,Hem,7);
            for(double Z=1.5;Z<H-.4;Z+=1.08+.52*UnitNoise())
            {
                const V A{Edge,-.34,Z};
                const double Bundle=UnitNoise()<.12 ? 2.5:4.7;
                const double Reach=Bundle+UnitNoise()*1.75;
                const V B=A+V{Side*Reach*.47,.46*UnitNoise(),-.1};
                const V C=A+V{Side*Reach,.76*UnitNoise(),-.94-UnitNoise()*2.1};
                const Coat Dye=UnitNoise()>.25 ? Yarn:Label;
                Pipe({A,B,C},.35+.16*UnitNoise(),Dye,5,false);
            }
        }
    }
    // Подвесы на лентах, несущий профиль от фермы до фермы.
    // Наименьшая высота 463 см. Верхняя граница камеры — 445 см.
    void Pendant(bool Diffuser)
    {
        if (Diffuser)
        {
            Box({0,0,464.55},{249.,18.6,3.1},{0xf0f8ff,.67f,0},.83);
            return;
        }
        constexpr Coat Shell{0xafb1a8,.4f,.21f};
        Box({-Base.X,0,549},{512,7,6},Iron,.48);
        Box({0,0,468.4},{255,22,5.5},Shell,.72);
        Box({0,0,465.6},{250,19.2,.64},Black,.18);
        for(double S:{-1.,1.})
        {
            Box({126*S,0,465.3},{3,21.8,3.9},Shell,.45);
            Box({0,S*10.4,465.1},{250.8,1.2,3.3},Shell,.32);
            for(double X:{-95.,-40.,40.,95.})
                Box({X,S*11.,465.6},{2.,.62,4.1},Steel,.18);
            const double D=68*S;
            Box({D,0,508.7},{2.7,.37,75.5},Steel);
            Box({D,0,473},{2.7,17,3.7},Iron,.42);
            for(double H:{475.,544.})
                Rod({D,-.82,H},{D,.82,H},.83,Steel,6);
            for(double Y:{-6.,6.})
                Round({D,Y,474.8},.85,.79,Polished,6);
        }
        Box({-46,0,543},{15,10,7},Grey,.71);
        // Ближняя к старому куполу коробка имеет ввод с внутренней стороны.
        const double Entry=Base.X<0 ? -16. : -99.;
        Cable({-46,0,540},{-46,0,508},{Entry,3,501},{Entry,0,472.},.83);
        Round({Entry,0,470},1.7,4.,Iron,8);
        // Кабель к распаечной коробке над краем балки.
        Rod({-46,4.,548},{-Base.X-248,4.,548},.74,Rubber,8);
        Rod({-46,4.,548},{-46,4.,544},.74,Rubber,8);
    }

    // Угольник приварен короткими проходами. Тёмная зона побежалости,
    // выпуклый валик и переменный шаг чешуек лежат на одной кромке.
    void Weld(V A,double Length)
    {
        Rod(A,A+AxisZ*Length,.58,{0x574538,.62f,.48f},7);
        for(double H=.3;H<Length-.4;H+=.52+UnitNoise()*.21)
        {
            const V P=A+AxisZ*H;
            const Coat Scale=UnitNoise()<.3 ? Iron:Steel;
            const double Radius=.32+UnitNoise()*.11;
            Rod(P+V{-.36,.26,0},P+V{.38,.23,.18},Radius,Scale,6);
        }
    }

    void Fittings()
    {
        // У роллеты нижняя планка остаётся на высоте 171 см. Ниже неё
        // открыт проём; кронштейны крепятся к косяку, а не к полотну.
        Base={-849,442,0}; Along=AxisY*(-1.);
        Box({0,1,171},{438,6,5},Blue,.52);
        Box({0,.8,167.8},{435,5.3,2.1},Rubber,.75);
        for(double Sign:{-1.,1.})
        {
            const double X=Sign*224;
            for(double H:{184.,304.,427.})
            {
                Box({X+Sign*9,6,H},{17,2.4,12},Teal,.25);
                Box({X,5,H},{5,2,12},Iron,.24);
                Weld({X+Sign*2,6.9,H-4.8},9.6);
                for(double D:{-3.2,3.2})
                {
                    const V A{X+11*Sign,7.1,H+D};
                    Rod(A,A+AxisY*.61,1.98,Iron,10);
                    Rod(A+AxisY*.58,A+AxisY*1.84,1.46,Steel,6);
                }
            }
            Box({X+Sign*10,16,33},{14,5,58},Black,.78);
            for(int I=0;I<3;++I) Box({X+Sign*10,18.52,17.+I*16},{13,.38,7.5},Amber);
        }
        // Силовой ввод привода, хомуты и кнопочный пост на правом откосе.
        Cable({236,19,253},{226,21,204},{243,20,192},{240,18,156},.87);
        for(double H:{162.,235.}) Box({238,18,H},{11,6,2},Grey);
        Box({240,17,143},{12,7.4,26},Amber,1.1);
        for(int I=-1;I<=1;++I)
        {
            const V A{240,20,143.+7*I};
            Rod(A,A+AxisY*2.1,2.91,Rubber);
            Rod(A+AxisY*2,A+AxisY*3.23,2.06,I ? Label:Enamel);
        }

        // Над табличкой — жестяной козырёк с лампой и вводом от коробки.
        Base={-396,-878,0}; Along=AxisX;
        Box({0,58,341},{182,18,4},Teal,.77);
        Box({0,66,337},{181,1.4,7},Iron,.28);
        Rod({-85,57,337},{85,57,337},1.82,{0xffe4b3,.5f,0},12);
        for(double S:{-1.,1.})
        {
            Box({86*S,57,337},{4,9,7},Label,.65);
            Box({69*S,2,349},{9,4,20},Teal,.45);
            Box({69*S,31,345},{4,59,4},Teal,.4);
            Rod({69*S,4,355},{69*S,43,346},1.33,Iron);
            for(double Z:{342.,356.})
                Rod({69*S,4,Z},{69*S,5.5,Z},1.08,Steel,6);
        }
        Cable({-87,10,335},{-100,21,350},{-91,46,332},{-86,57,338},.78);

        // Кнопки на сгибе карты и цветные канцелярские булавки.
        Base={76,-869.7,204.5};
        for(double X:{-97.03,97.03}) for(double H:{-61.9,61.9})
        {
            const V P{X,0,H};
            Rod(P,P+AxisY*.63,1.43,Brass);
            Rod(P+AxisY*.62,P+AxisY*1.14,.9,Iron,6);
        }
        for(V P: {V{-5.96,0,11.56},V{64.41,0,.29}})
        {
            Rod(P,P+V{.11,1.53,.44},.18,Steel,6);
            Rod(P+V{.11,1.42,.41},P+V{.17,2.56,.74},.85,Enamel);
        }
    }

#include "P35BayEquipment.inl"

public:
    explicit Builder(FRefinedSection& Section):Mesh(Section){}
    void Lamps(bool Diffuser)
    {
        Along=AxisX;
        Base={48,-94,0}; Pendant(Diffuser);
        Base={-52,185,0}; Pendant(Diffuser);
    }
    void Build()
    {
        Base={0,-878,0};
        Electrics();
        // Рейка упирается в поперечины сетки. Все пять штырей
        // закреплены на ней, включая два над свободными ячейками.
        Rod({-609.,11.8,253.71},{-548.,11.8,222.48},1.04,Iron);
        for(int I=0;I<5;++I)
            Spanner({-603.7+12.5*I,16.4,251.-6.4*I},4.1-.55*I,I%2 ? Steel:Polished);
        Jack();
        Compressor();
        Base={0,1000,0}; Along=AxisX*(-1.);
        Bench(349);
        Base={1000,0,0}; Along=AxisY;
        Bench(567);
        Cart();
        Gate();
        Drain();
        Base={993,-784,110}; Along=AxisY;
        Rug(328,208);
        Base={-810,993,114}; Along=AxisX*(-1.);
        Rug(268,172);
        Lamps(false);
        Tyres();
        Base={-26.4,-844.4,0}; Extinguisher();
        Base={363,-832,0}; Extinguisher();
        Base={-629,899,0}; Along=AxisX*(-1.); Extinguisher();
        Base={-819,712,0}; Along=AxisY*(-1.); Extinguisher();
        Base={-798,-167,0}; Extinguisher();
        Equipment();
        Fittings();
        DryingRack();
        WestBoard();
    }
};
// В исходном P35M сварены стенд, два верстака и их упрощённый инструмент.
// Выбираем только геометрию в габаритах подвесов и банок. У кабеля за
// стойкой другая глубина, ему и всей остальной проводке оставляем прежние UV.
inline bool ClearRacks(const FSection& Source,FRefinedSection& Result)
{
    const auto Area=[](const float* P)
    {
        const double X=P[0],Y=P[1],Z=P[2];
        if (X>-976.8 && X<-973.2 && Y>-731. && Y<-657. && Z>143.5 && Z<202.) return 6;
        if (X>-611 && X<-547 && Y>-865.3 && Y<-861.5 && Z>175 && Z<265) return 1;
        auto Bench=[Z](double Along,double Depth)
        {
            if (std::abs(Along)<51 && Depth>86 && Depth<96 && Z>99.9 && Z<132) return 2;
            const double D=std::abs(Depth-36);
            if (Along>-209 && Along<185 && Depth>31 && Depth<42 && Z>135 && Z<220 &&
                (Z<186 || D<1.51 || std::abs(D-2.5)<.01 || std::abs(D-4.45)<.01)) return 1;
            return 0;
        };
        if (int Group=Bench(-X-349,1000-Y)) return Group+1;
        if (int Group=Bench(Y-567,1000-X)) return Group+3;
        return 0;
    };
    std::vector<Index> Remap(Source.NumVertices);
    std::vector<std::uint8_t> Groups(Source.NumVertices);
    Result.Vertices.reserve(Source.NumVertices);
    for(Index I=0;I<Source.NumVertices;++I)
    {
        const FVertex Vtx=Source.Vertex(I);
        Groups[I]=std::uint8_t(Area(Vtx.Position));
        if (!Groups[I])
        {
            Remap[I]=Index(Result.Vertices.size());
            Result.Vertices.push_back(Vtx);
        }
    }
    std::array<Index,7> Faces{};
    Result.Indices.reserve(Source.NumIndices);
    for(Index I=0;I<Source.NumIndices;I+=3)
    {
        const Index A=Source.IndexAt(I),B=Source.IndexAt(I+1),C=Source.IndexAt(I+2);
        const auto Group=Groups[A];
        if (Group!=Groups[B] || Group!=Groups[C])
            return false;
        if (Group) ++Faces[Group];
        else Result.Indices.insert(Result.Indices.end(),{Remap[A],Remap[B],Remap[C]});
    }
    // Прерываем запекание, если при переэкспорте мастерской изменился комплект.
    // 5 ключей на сетке, по 12 ключей, 8 накладок, 4 молотка и 8 банок на пост.
    // Последняя группа — шесть старых Y-ключей западной стены.
    constexpr Index Wall=5*48,Bench=12*48+8*12+4*24,Bottles=8*48;
    return Faces==std::array<Index,7>{0,Wall,Bench,Bottles,Bench,Bottles,6*48};
}
// У листа на щите и двух ковров разные опоры. Разбиваем только эти
// прямоугольники MI_35, сохраняя все четыре угла и поля атласа.
inline bool HangPrints(const FSection& Source,FRefinedSection& Out)
{
    if (Source.Material!=35 || Source.NumVertices%4 || Source.NumIndices!=Source.NumVertices/4*6)
        return false;
    const auto Read=[](const float* P){return V{P[0],P[1],P[2]};};
    int Maps=0,Rugs=0;
    for(Index Q=0;Q<Source.NumVertices/4;++Q)
    {
        constexpr Index Pair[]={0,1,2,0,2,3};
        for(Index J=0;J<6;++J)
            if(Source.IndexAt(Q*6+J)!=4*Q+Pair[J]) return false;
        const auto A=Source.Vertex(4*Q),B=Source.Vertex(4*Q+1),C=Source.Vertex(4*Q+2);
        const auto Start=Index(Out.Vertices.size());
        const bool Paper=A.UV[0]<.01f && std::abs(A.UV[1]-.322265625f)<.001f;
        const bool Cloth=A.UV[0]<.01f && std::abs(A.UV[1]-.650390625f)<.001f;
        if(!Paper && !Cloth)
        {
            for(Index J=0;J<4;++J) Out.Vertices.push_back(Source.Vertex(4*Q+J));
            for(auto J:Pair) Out.Indices.push_back(Start+J);
            continue;
        }
        const V Origin=Read(A.Position),U=Read(B.Position)-Origin,H=Read(C.Position)-Read(B.Position);
        const V N=Read(A.Normal);
        if(H.Z<120 || U.Cross(H).Dot(N)>-20000.) return false;
        if(Paper) ++Maps; else ++Rugs;
        const Index Across=Paper ? 48 : 72,Up=Paper ? 20 : 24;
        const auto Surface=[&](double X,double Z)
        {
            const V P=Origin+U*X+H*Z;
            // Ткань лежит на подкладке. У скоб сверху складки сходят на нет,
            // у свободного нижнего края отступ от стены до 2.5 см.
            const double Edge=std::sin(.5*Circle*X),Y=1.-Z;
            const double Wave=std::sin(Circle*(X*6.4+.14*Z)+Origin.X)
                            +.47*std::sin(Circle*(11.2*X-.18*Z));
            if(Cloth)
                return P+N*(Edge*Y*(1.32+.76*Wave));
            // Совмещаем рёбра бумажных сгибов с сеткой четвертей в g_wall.
            const double Ridge=std::pow(std::cos(2.*Circle*X),16)+std::pow(std::cos(Circle*Z),16);
            return P+N*(Edge*std::sin(.5*Circle*Z)*(.17*Ridge+.11+.07*Wave));
        };
        for(Index J=0;J<=Up;++J) for(Index I=0;I<=Across;++I)
        {
            const double X=double(I)/Across,Z=double(J)/Up;
            const V P=Surface(X,Z);
            const V Dx=Surface(X+.001,Z)-Surface(X-.001,Z);
            const V Dz=Surface(X,Z+.001)-Surface(X,Z-.001);
            const V Normal=Dz.Cross(Dx).Unit();
            FVertex Point=A;
            Point.Position[0]=float(P.X); Point.Position[1]=float(P.Y); Point.Position[2]=float(P.Z);
            Point.Normal[0]=float(Normal.X); Point.Normal[1]=float(Normal.Y); Point.Normal[2]=float(Normal.Z);
            Point.UV[0]=float(A.UV[0]+X*(B.UV[0]-A.UV[0]));
            Point.UV[1]=float(A.UV[1]+Z*(C.UV[1]-A.UV[1]));
            Out.Vertices.push_back(Point);
            if(!I || !J) continue;
            const Index K=Index(Out.Vertices.size()-1);
            Out.Indices.insert(Out.Indices.end(),{K-Across-2,K-Across-1,K,K-Across-2,K,K-1});
        }
    }
    return Maps==1 && Rugs==2;
}
} // namespace PosadkaBake::Bay

namespace PosadkaBake
{
// Storage живёт до копирования FSection в FMeshDescription. Сохраняем
// исходный P35M, порядок секций и границы печатных областей в UV.
inline bool DressBay(std::vector<FSection>& Sections,std::vector<FRefinedSection>& Storage)
{
    if(Sections.size()!=10 || Sections[0].Material!=27 || Sections[2].Material!=1 ||
       Sections[3].Material!=29 || !Storage.empty())
        return false;
    Storage.resize(3);
    if(!Bay::HangPrints(Sections[9],Storage[2])) return false;
    Sections[9]=Storage[2].View(35);
    for(std::size_t I=0;I<2;++I)
    {
        const auto S=Sections[2+I];
        auto& Detail=Storage[I];
        if (I==0)
        {
            if (!Bay::ClearRacks(S,Detail)) return false;
            Bay::Builder(Detail).Build();
        }
        else
        {
            Detail.Vertices.resize(S.NumVertices);
            Detail.Indices.resize(S.NumIndices);
            std::memcpy(Detail.Vertices.data(),S.Vertices,sizeof(FVertex)*S.NumVertices);
            std::memcpy(Detail.Indices.data(),S.Indices,sizeof(std::uint32_t)*S.NumIndices);
            Bay::Builder(Detail).Lamps(true);
            for(std::size_t J=S.NumVertices;J<Detail.Vertices.size();++J)
                for(float& U:Detail.Vertices[J].UV) U=.5f;
        }
        Sections[2+I]=Detail.View(S.Material);
    }
    return true;
}
}
