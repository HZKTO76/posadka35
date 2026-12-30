// №27. См UE. Поручни, подушка и начало координат те же, что в «Двух стуках».
// Здесь у Утюга другой пациент. Геометрия статична относительно каталки.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaBill::Props
{
using PosadkaStory::Handset::Mesh;

namespace Transfer
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStarlet::Room::Craft::Pen;

constexpr Finish Serge{0x173a46,.94f,0.f},Cuff{0x546f6d,.92f,0.f},Binding{0x14252e,.78f,.01f},
    Ecru{0xb6baa2,.83f,0.f},Cotton{0x60968e,.91f,0.f},Mint{0x65b393,.37f,.015f},
    Valve{0x096560,.35f,.06f},Hose{0x8fb6ab,.47f,.01f},Tank{0x0e496c,.33f,.21f},
    Skin{0xaa6545,.63f,.006f},Cheek{0xaf644a,.65f,.0f},Crease{0x74402e,.72f,0.f},
    Canvas{0x60170c,.86f,0.f},Lining{0x4c504b,.89f,0.f},Piping{0x230a07,.64f,.01f},
    Braid{0x312c24,.94f,.015f},Web{0x514c41,.91f,.01f},Label{0xd7cda7,.81f,0.f},
    Stitch{0xab9370,.96f,0.f},Print{0x081417,.78f,0.f};

// Производные в точке, в том числе на общем шве первого и последнего столбцов.
template<class Shape,class Palette>
inline void Surface(Mesh& M,int W,int H,Shape At,Palette Paint)
{
    const auto Step=Mesh::Index(W+1);
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double U=double(I)/W,V=double(J)/H;
        const auto A=Minus(At(U+.0001,V),At(U-.0001,V));
        const auto B=Minus(At(U,V+.0001),At(U,V-.0001));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(At(U,V),Unit(Cross(A,B)),Paint(I,J));
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Step-1,K-1,K,K-Step-1,K,K-Step});
    }
}

inline double Bell(double X){return std::exp(-X*X);}
inline double Flank(double X){return Bell(X*X);}

// Объём под сукном. Раскрытые плечи, руки поперёк живота, разные углы колен,
// опущенная вбок правая стопа. Стёжка собирается в складки у боковых швов.
inline Point Drape(double U,double V)
{
    const double T=2.*U-1.,K=T*T;
    const double X=34.9*T+.41*std::sin(14.*V)+.36*std::sin(2.*T+31.*V);
    const double Start=-64.6+10.3*K+.85*std::sin(X*.19);
    const double Y=Start+(94.-3.8*K-Start)*V+.49*std::sin(X*.17);
    const double Shoulder=Flank((X+.9)/23.9)*Bell((Y+46.)/15.);
    const double Chest=Flank((X-1.)/18.2)*Bell((Y+29.)/24.);
    const double Torso=Flank((X+.7)/17.5)*Bell((Y-1.)/24.);
    const double Neck=Flank(X/10.4)*Bell((Y+65.)/12.);
    double H=14.*Shoulder+13.6*Chest+14.7*Torso+17.1*Neck;
    H+=4.8*Flank((X+1.9)/15.2)*Bell((Y+15.+.23*X)/5.2);
    for (double D:{-1.,1.})
    {
        H+=8.1*Bell((X-D*(20.8-.05*(Y+25.)))/5.8)*Flank((Y+26.)/22.);
        const double Leg=X-D*(8.3+Y*.055)-1.2*std::sin(Y*.063);
        H+=11.4*Bell(Leg/9.2)*Bell((Y-28.)/23.);
        H+=(7.4+2.7*D)*Bell(Leg/7.94)*Bell((Y-46.+D*5.)/10.);
        H+=9.5*Bell(Leg/7.8)*Bell((Y-65.)/16.);
        H+=(16.+2.*D)*Bell((Leg-1.7*D)/6.24)*Bell((Y-83.+2.*D)/7.8);
    }
    const double Wave=std::sin(X*.48+.072*Y+.94*std::sin(.17*Y-.1*X));
    const double Gusset=.6*std::cos(.84*X-.18*Y)+.45*std::sin(.44*Y-.38*X);
    const double Seam=Bell(6.*std::sin((X+Y+.6*Wave)*.16))+Bell(6.*std::sin((Y-X)*.16));
    const double Edge=Bell(V*66.)+Bell((1.-V)*63.)+Bell((1.-K)*13.);
    return {X,Y,85.6+H+(.43+.78*K)*Wave+Gusset*(.53+.41*K)-.34*Seam+.92*Edge};
}

inline void Cover(Mesh& M)
{
    constexpr int W=60,H=120;
    Surface(M,W,H,Drape,[](int I,int J)
    {
        if (I==0 || J==0 || I==W || J==H) return Binding;
        if (J<5 || J>H-3 || I==1 || I==W-1) return Cuff;
        return J==6 || J==8 || J==H-6 ? Ecru:Serge;
    });
    // Возврат заправленного края до матраса, включая вырез у изголовья.
    for (int Side=0;Side<4;++Side)
    {
        Surface(M,Side%2 ? H:W,5,[=](double U,double V)
        {
            auto P=Side==0 ? Drape(U,0.):Side==1 ? Drape(1.,U):
                   Side==2 ? Drape(1.-U,1.):Drape(0.,1.-U);
            const double Bow=.65*std::sin(Pi*V);
            return Point{P.X*(1.+Bow*.025),P.Y+Bow*(P.Y/94.),P.Z+(P.Z-82.45)*(V-1.)};
        },[](int,int J){return J>=4 ? Binding:Serge;});
    }
}

inline void Patient(Mesh& M)
{
    // Лицо анонимного пассажира. Верхняя половина лица видна между
    // резинкой шапочки и маской. Веки сомкнуты, голова опирается на подушку.
    const auto Head=[](double U,double V)
    {
        const double A=2.*Pi*U,B=2.92*(V-.5);
        const double Y=-78.8+11.36*std::sin(B);
        const double X=8.76*std::cos(A)*std::cos(B)*(1.-.154*std::sin(B));
        const double Z=104.6-9.68*std::sin(A)*std::cos(B);
        const double Ridge=.86*Bell((std::abs(X)-3.6)/2.4)*Bell((Y+81.2)/1.19);
        const double Lid=.57*Bell((std::abs(X)-3.4)/2.1)*Bell((Y+79.)/1.25);
        return Point{X,Y,Z+Ridge-Lid+.82*Bell(X/1.25)*Bell((Y+77.)/3.7)};
    };
    Surface(M,60,38,Head,[](int,int J){return J>21 ? Cheek:Skin;});
    Tube(M,Skin,6.43,28,0.,{{0.,-75.,101.},{0.,-58.,96.}});
    for (double D:{-1.,1.})
    {
        Surface(M,18,10,[=](double U,double V)
        {
            const double A=2.*Pi*U,B=2.94*(V-.5);
            return Point{8.21*D+1.22*std::cos(A)*std::cos(B),-77.6+2.72*std::sin(B),
                         103.35-1.62*std::sin(A)*std::cos(B)};
        },[](int,int){return Cheek;});
        // Рельеф века и брови повторяют кривизну скул.
        for (int Row=0;Row<2;++Row)
        {
            Surface(M,18,3,[=](double U,double V)
            {
                const double A=1.5*Pi+D*.40+(U-.5)*(Row ? .62:.44);
                const double B=.5+(Row ? -.079+.026*std::abs(U-.5):.003+.016*std::sin(Pi*U))
                    +(V-.5)*(Row ? .013:.007)*(.43+.57*std::sin(Pi*U));
                auto P=Head(A/(2.*Pi),B);
                P.Z+=.054;
                return P;
            },[=](int,int){return Row ? Braid:Welt;});
        }
    }
    Surface(M,64,15,[](double U,double V)
    {
        const double A=2.*Pi*U,B=-1.564+1.211*V;
        const double R=std::cos(B)*(9.37-1.52*Bell((V-1.)*25.)+.26*std::sin(A*17.+4.*V)+.11*std::sin(A*31.)+.49*Bell(9.*(V-.66)));
        return Point{R*std::cos(A),-78.8+12.14*std::sin(B),104.6-1.146*R*std::sin(A)};
    },[](int,int J){return J>=14 ? Ecru:Cotton;});
    // Маска с мягким ободком, отводом и отверстиями выдоха.
    Surface(M,48,16,[](double U,double V)
    {
        const double A=2.*Pi*U,R=std::cos(1.56*V);
        const double X=R*5.66*std::cos(A),Y=R*6.69*std::sin(A);
        return Point{X*(1.+.25*Y/6.69),Y-72.27,110.34-.61*Y+6.48*std::sin(1.56*V)};
    },[](int,int J){return J<2 ? Valve:J==2 ? Ecru:Mint;});
    for (double D:{-1.,1.})
    {
        Tube(M,Ecru,.39,9,1.8,{{D*5.3,-74.,112.4},{D*7.74,-75.,109.9},
            {D*8.73,-78.,106.2},{D*7.4,-82.,99.},{D*6.,-82.,97.}});
        for (int J=-1;J<=1;++J)
        {
            const double Y=J*.88,Z=110.34-.61*Y+6.48*std::sqrt(1.-.67*.67-Y*Y/(6.69*6.69));
            const double X=D*.67*5.66*(1.+.25*Y/6.69);
            Shell(M,{X,Y-72.27,Z-.23},Axis::Top,.58,.58,.34,.29,Valve,3);
        }
    }
    Shell(M,{0.,-72.,115.8},Axis::Top,3.13,3.13,2.06,1.565,Valve,6,.29);
    Shell(M,{0.,-72.,117.55},Axis::Top,2.21,2.21,1.27,1.105,Ecru,5,.21);
}

inline void Oxygen(Mesh& M)
{
    // Переносной кислород на левом борту, ниже уровня матраса.
    constexpr double X=-40.58,Y=-25.;
    Shell(M,{-33.,Y,34.},Axis::Top,5.13,2.31,36.2,.52,Steel);
    for (double Z:{37.,54.})
    {
        Shell(M,{-33.,Y,Z},Axis::Face,4.7,2.9,7.5,.83,Steel);
        Shell(M,{X,Y,Z-1.25},Axis::Top,12.13,12.13,2.5,6.065,Trim,7,.37);
        Shell(M,{X-5.89,Y,Z},Axis::Face,3.42,2.51,.48,.37,Nickel);
    }
    M.Part({X,Y,29.},Axis::Top,0.,0.,10,{
        {0.,4.44,-90.,Trim},{.21,5.4,-44.,Trim},{1.26,5.77,-9.,Trim},
        {2.4,5.74,0.,Tank},{10.,5.74,0.,Tank},{14.,5.74,0.,Label},
        {23.,5.74,0.,Tank},{26.8,5.57,8.,Tank},{28.5,4.97,29.,Tank},
        {30.1,3.42,60.,Tank},{30.58,2.17,79.,Tank},{30.67,1.55,87.,Steel},
        {32.7,1.55,0.,Steel},{33.2,1.04,64.,Nickel}});
    Shell(M,{X,Y,61.9},Axis::Top,4.,4.,1.49,1.92,Valve,8,.26);
    Tube(M,Hose,.49,10,3.7,{{0.,-72.,118.34},{-4.2,-72.3,119.81},{-10.5,-73.,112.6},
        {-14.3,-74.,99.7},{-21.,-74.4,94.7},{-29.,-76.8,88.5},{-44.8,-74.,85.},
        {-45.4,-66.,81.2},{-45.4,-38.,75.6},{-45.31,-26.,66.2},{-40.58,-25.,63.14}});
}
}

inline Mesh Cart()
{
    Mesh M=PosadkaBeat::Gurney(false);
    Transfer::Cover(M);
    Transfer::Patient(M);
    Transfer::Oxygen(M);
    return M;
}

namespace Transfer
{
// Метка дежурной бригады. Тот же штамп на подкладке виден сверху,
// когда на ручке нет обычного ярлыка с фамилией.
inline void Mark(Pen P)
{
    P.Line(.27,Print,{{-5.9,-1.23},{-5.9,1.23}});
    P.Line(.23,Print,{{-5.8,.81},{-6.32,.81},{-6.68,.51},{-6.72,-.33},{-6.42,-.72},{-6.13,-.79},
        {-5.54,-.79},{-5.13,-.48},{-5.05,.34},{-5.28,.72},{-5.64,.81},{-6.,.81}});
    P.Line(.28,Print,{{-4.6,-1.19},{-3.97,1.04},{-3.69,1.04},{-3.1,-1.19}});
    P.Line(.24,Print,{{-4.43,-.46},{-3.31,-.46}});
    P.Line(.27,Print,{{-2.51,-1.18},{-2.51,1.07},{-1.21,1.07},{-1.21,-1.18}});
    P.Line(.24,Print,{{.42,-1.18},{.42,1.19}});
    P.Line(.24,Print,{{.51,1.13},{1.82,-1.11}});
    P.Line(.24,Print,{{1.91,-1.18},{1.91,1.19}});
    P.Line(.185,Print,{{2.94,1.08},{2.59,1.08},{2.39,.85},{2.39,.58},{2.58,.36},{2.9,.36},{3.09,.59},
        {3.09,.86},{2.89,1.08},{2.76,1.08}});
    P.Line(.18,Print,{{2.27,.01},{3.23,.01}});
    P.Line(.33,Print,{{4.21,1.06},{5.93,1.06},{4.9,-1.19}});
    P.Line(.26,Print,{{4.43,-.17},{5.93,-.17}});
}

inline void Flap(Mesh& M,double D)
{
    const Axis A=D<0. ? Axis::Face:Axis::Back;
    Shell(M,{D*12.59,0.,10.87},A,20.1,11.81,.91,1.26,Piping,5,.27);
    Shell(M,{D*13.43,0.,10.88},A,19.3,11.1,.29,.88,Canvas,4,.13);
    Shell(M,{D*13.64,0.,15.11},A,18.35,1.06,.18,.51,Braid);
    for (int I=-21;I<=21;++I)
    {
        Stroke(M,{D*13.83,.42*I,15.11},.114,.22,.48,Steel);
        Stroke(M,{D*13.739,.42*I,5.92},.063,.22,.08,Stitch);
    }
    Shell(M,{D*13.83,-7.88,15.11},A,1.57,1.22,.33,.47,Nickel);
    Shell(M,{D*14.04,-7.88,13.55},A,.79,2.95,.24,.39,Steel);
    Shell(M,{D*14.22,-7.88,13.1},A,.37,1.13,.095,.18,Piping);
    if (D<0.)
    {
        Shell(M,{-13.72,0.,10.41},A,16.63,5.88,.18,.61,Braid);
        Shell(M,{-13.88,0.,10.41},A,15.99,5.22,.09,.43,Label);
        Mark({M,{-13.991,0.,10.41}});
    }
    else
    {
        // Звезда службы и жёлтая полоса светоотражателя на дальней стороне.
        Shell(M,{13.72,0.,10.41},A,8.28,8.28,.21,4.14,Valve,8);
        for (int I=0;I<3;++I)
        {
            const auto First=M.Vertices.size();
            Stroke(M,{13.96,0.,0.},.085,1.44,6.86,Ecru);
            const double B=I*Pi/3.;
            for (auto K=First;K<M.Vertices.size();++K)
            {
                auto& V=M.Vertices[K];
                for (auto* P:{V.Position,V.Normal})
                {
                    const double Y=P[1],Z=P[2];
                    P[1]=float(Y*std::cos(B)-Z*std::sin(B));
                    P[2]=float(Y*std::sin(B)+Z*std::cos(B));
                }
                V.Position[2]+=10.41f;
            }
        }
        for (double S:{-1.,1.}) Stroke(M,{13.78,S*6.71,10.41},.16,4.,1.52,Label);
    }
    // Петли ручек откинуты наружу. Пряжки и регулировочные ремни не
    // загораживают горловину при съёмке сверху.
    for (double Y:{-12.57,12.57})
    {
        Shell(M,{D*12.74,Y,10.95},A,3.76,17.41,.84,.75,Braid,4,.19);
        Shell(M,{D*13.5,Y,10.56},A,3.32,15.22,.23,.54,Web,3);
        for (int I=0;I<=16;++I) for (double S:{-1.,1.})
            Stroke(M,{D*13.745,Y+S*1.26,3.56+I*.76},.071,.11,.39,Stitch);
        Shell(M,{D*13.69,Y,16.83},A,3.89,2.74,.64,.55,Nickel);
        Shell(M,{D*14.24,Y,16.83},A,3.17,1.83,.23,.27,Braid);
        Shell(M,{D*13.67,Y,4.17},A,1.19,1.19,.32,.595,Steel,5,.12);
    }
    Tube(M,Braid,1.05,12,3.76,{{D*13.65,-12.57,16.9},{D*15.5,-12.57,22.76},
        {D*16.,-8.71,24.3+.75*D},{D*16.,8.71,24.3+.75*D},{D*15.5,12.57,22.76},{D*13.65,12.57,16.9}});
    Tube(M,Piping,1.42,16,0.,{{D*16.,-6.92,24.3+.75*D},{D*16.,6.92,24.3+.75*D}});
}
}

inline Mesh Bag()
{
    using namespace Transfer;
    Mesh M;
    // Раскрытый жёсткий саквояж. Контур заворачивается внутрь,
    // отделка идёт до самого дна. Перемычек поперёк проёма нет.
    M.Part({},Axis::Top,16.,7.2,12,{
        {0.,4.63,-90.,Rubber},{.3,5.51,-31.,Rubber},{.9,5.97,-8.,Piping},
        {2.35,6.,0.,Piping},{2.85,5.89,14.,Canvas},{4.4,5.88,0.,Canvas},
        {9.17,5.91,0.,Canvas},{16.2,5.82,0.,Canvas},{17.7,5.88,0.,Label},
        {18.6,5.86,0.,Canvas},{18.95,5.93,-13.,Piping},{19.44,5.93,11.,Piping},
        {19.72,5.78,72.,Steel},{19.72,5.31,111.,Steel},{19.47,5.21,171.,Piping},
        {18.91,5.21,180.,Piping},{17.,5.34,184.,Lining},{13.,5.31,180.,Lining},
        {6.,5.28,180.,Lining},{3.1,5.03,164.,Lining},{2.36,4.33,124.,Lining},
        {2.14,3.22,94.,Lining}});
    Shell(M,{0.,0.,2.11},Axis::Top,34.5,18.5,.21,1.81,Web);
    Shell(M,{0.,0.,2.3},Axis::Top,16.,5.1,.08,.52,Label);
    Mark({M,{0.,0.,2.405},true});
    for (double D:{-1.,1.})
    {
        Flap(M,D);
        // Внутренние пустые лямки для фиксации ампул.
        for (int I=-3;I<=3;++I)
        {
            const double Y=I*3.54;
            Surface(M,16,3,[=](double U,double V)
            {
                const double T=2.*U-1.;
                return Point{D*(12.57-1.37*std::cos(T*Pi*.5)),Y-D*1.65*T,6.25+3.11*V};
            },[](int,int J){return J==0 || J==3 ? Braid:Cuff;});
        }
    }
    return M;
}
}
