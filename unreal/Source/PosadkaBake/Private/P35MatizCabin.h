// Matiz M150. Профили сидений и панели приборов в сантиметрах UE.
// Лицевая сторона приборов обращена к заднему свесу (-X).
#pragma once
#include "P35Niva.h"

namespace PosadkaBake::MatizCabin
{
using Niva::Vec;
using Niva::Surface;
using Niva::Forward;
using Niva::Right;
using Niva::Up;
using Niva::Pi;
using Niva::Chrome;
using Niva::Steel;
using Niva::Barrel;
using Niva::Black;
using Niva::Seal;
using Niva::Ink;
using Niva::Felt;

inline constexpr Surface Plastic{1,0x171b20,.6f,.03f},Vinyl{1,0x0f1215,.69f,.05f},
    Graphite{1,0x090b0f,.36f,.2f},Shadow{1,0x010102,.83f,0},
    Needle{1,0xe76228,.42f,.02f},Ice{1,0x1f8292,.35f,.12f},Screen{1,0x786f30,.28f,.03f},
    Red{1,0x8f0705,.3f,.1f},Blue{1,0x133c7b,.34f,.06f},
    Fabric{1,0x1b2025,.92f,.01f},Weave{1,0x2e363e,.88f,.01f},Welt{1,0x11151a,.91f,.03f};

struct Cabin
{
    Niva::Car G{false,0};

    // Шесть стыкующихся патчей суперэллипсоида. Основания векторов
    // задают наклон спинки, нароста над приборами и дверного подлокотника.
    void Pad(Vec C,Vec X,Vec Y,Vec Z,Surface Mat,int R=4,int Steps=4)
    {
        const Vec Axis[]={X,Y,Z};
        const auto Pow=[&](double V){return std::pow(std::abs(V),R);};
        const auto Div=[&](Vec D){return std::max(Steps,int(std::ceil(std::sqrt(D.Dot(D))*.36)));};
        for (int I=0;I<3;++I) for (double S:{-1.,1.})
        {
            const auto N=Axis[I]*S,A=Axis[(I+1)%3],B=Axis[(I+2)%3];
            G.Grid(Mat,Div(A),Div(B),N,[&](double U,double V)
            {
                const double P=U*2.-1.,Q=V*2.-1.;
                return C+(N+A*P+B*Q)*std::pow(1.+Pow(P)+Pow(Q),-1./R);
            });
        }
    }

    // Центр на лицевой поверхности. Локальная ось N направлена наружу.
    void Button(Vec C,Vec N,double R,double Depth,Surface Mat,int Steps=16)
    {
        const auto X=N.Cross(Up).Unit(),Y=N.Cross(X);
        auto Arc=[&](double T){return X*std::cos(2.*Pi*T)+Y*std::sin(2.*Pi*T);};
        G.Grid(Mat,Steps,2,X,[&](double U,double V)
        {
            const double Edge=V==1. ? .085 : 0.;
            return C+Arc(U)*(R*(1.-Edge))-N*(V==0. ? Depth : V==1. ? 0. : Depth*.16);
        });
        auto& M=G.Out[1];
        const auto Base=std::uint32_t(M.Vertices.size());
        for (int I=-1;I<Steps;++I)
        {
            const auto P=I<0 ? C : C+Arc(double(I)/Steps)*(R*.915);
            M.Vertices.push_back({{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
                {-12.f-Mat.R,-12.f-Mat.M},{std::uint8_t(Mat.RGB>>16),std::uint8_t(Mat.RGB>>8),
                 std::uint8_t(Mat.RGB),255}});
            if (I>=0) M.Indices.insert(M.Indices.end(),{Base,Base+1+(I+1)%Steps,Base+1+I});
        }
    }

    void Rim(Vec C,double R,double Wire,Surface Mat)
    {
        G.Grid(Mat,32,8,Right,[&](double U,double V)
        {
            const double A=U*2.*Pi,B=V*2.*Pi;
            return C+(Right*std::cos(A)+Up*std::sin(A))*(R+Wire*std::cos(B))+Forward*(Wire*std::sin(B));
        });
    }

    // У каждого дефлектора есть отдельные вертикальные и горизонтальные ламели.
    void Vent(Vec P,double R)
    {
        Button(P,Forward*(-1.),R+.27,2.64,Shadow,28);
        Rim(P,R,.57,Graphite);
        Rim(P-Forward*.32,R+.19,.11,Steel);
        for (int J=-3;J<=3;++J)
        {
            const double Q=J*R*.24,H=std::sqrt(R*R-Q*Q);
            G.Rod(P+Vec{-.34,-H,Q},P+Vec{-.34,H,Q},.103,Plastic,6);
            if (J%2) G.Rod(P+Vec{-.09,Q,-H},P+Vec{-.09,Q,H},.086,Vinyl,5);
        }
        G.Box(P+Vec{-.52,.3,0},{.59,1.75,.49},Black);
    }

    // Деления спидометра на печатной шкале. Для каждой черты один
    // прямоугольник, без дополнительного материала или атласа.
    void Label(Vec P,int Value)
    {
        constexpr unsigned Digits[]={63,6,91,79,102,109,125,7,127,111};
        const int Count=Value>=100 ? 3 : Value>=10 ? 2 : 1;
        for (int D=0;D<Count;++D)
        {
            const auto Centre=P+Right*(.33*(.5*(Count-1)-D));
            const auto Bits=Digits[Value%10];
            Value/=10;
            constexpr double Segment[][2]={{0.,.19},{.11,.095},{.11,-.095},{0.,-.19},
                                          {-.11,-.095},{-.11,.095},{0.,0.}};
            for (int K=0;K<7;++K)
            {
                if (!(Bits&(1u<<K))) continue;
                const double Y=Segment[K][0],Z=Segment[K][1];
                G.Grid(Ink,1,1,Forward*(-1.),[&](double U,double V)
                {
                    return Centre+Vec{0.,Y+(U-.5)*(Y==0. ? .18 : .041),Z+(V-.5)*(Y==0. ? .041 : .15)};
                });
            }
        }
    }

    void Dial(Vec P,double R,int Ticks,double Angle)
    {
        Button(P,Forward*(-1.),R,2.43,Shadow,34);
        Rim(P,R,.15,Graphite);
        Rim(P-Forward*.05,.91*R,.124,Ice);
        for (int I=0;I<=Ticks;++I)
        {
            const double A=Pi*(.18+I*1.64/Ticks);
            const Vec Out={0,-std::sin(A),-std::cos(A)};
            const auto B=P-Forward*.12;
            G.Rod(B+Out*(R*(I%4 ? .75 : .66)),B+Out*(R*.86),I%4 ? .04 : .072,Ink,5);
            if (Ticks==36 && I%4==0) Label(B+Out*(R*.535),I*5);
        }
        const Vec D={0.,std::sin(Angle),std::cos(Angle)};
        G.Rod(P-Forward*.23-D*(R*.23),P-Forward*.23+D*(R*.8),.083,Needle,6);
        Button(P-Forward*.36,Forward*(-1.),R*.132,.35,Graphite,10);
    }

    void Centre(Vec C)
    {
        // Центральный блок: пара сопел, аварийка и клавиши, поворотные
        // регуляторы климата, магнитола формата 1 DIN и карман под ней.
        Pad(C+Vec{3.,0.,-.4},{4.8,0,0},{0,13.35,0},{1.7,0,19.6},Vinyl,6,6);
        Pad(C,{1.04,0,0},{0,12.37,0},{1.7,0,18.91},Graphite,6,6);
        for (double S:{-1.,1.})
        {
            Vent(C+Vec{-1.85,S*5.62,13.15},4.35);
            Pad(C+Vec{-1.14,S*7.,6.2},{.73,0,0},{0,2.85,0},{0,0,1.38},Seal,3);
            G.Box(C+Vec{-1.9,S*7.,6.53},{.09,1.2,.14},Steel);
        }
        Pad(C+Vec{-1.18,0.,6.2},{.72,0,0},{0,3.2,0},{0,0,1.4},Seal,3);
        const auto H=C+Vec{-1.94,0,6.2};
        G.Rod(H+Vec{0.,-.83,-.54},H+Vec{0.,.83,-.54},.11,Red,5);
        for (double S:{-1.,1.}) G.Rod(H+Vec{0.,S*.83,-.54},H+Up*.81,.11,Red,5);

        for (int J=-1;J<=1;++J)
        {
            const auto P=C+Vec{-1.66,J*6.64,-.18};
            Button(P,Forward*(-1.),2.87,1.87,Shadow,24);
            Button(P-Forward*1.36,Forward*(-1.),2.06,1.56,Black,22);
            for (int K=-5;K<=5;++K)
            {
                const double A=.38*K;
                const auto D=Vec{0,std::sin(A),std::cos(A)};
                const auto Q=P-Forward*.09;
                G.Rod(Q+D*2.39,Q+D*2.7,.083,J==-1 ? (K>0 ? Red : Blue) : Steel,5);
            }
            G.Rod(P+Vec{-1.63,-.64,-1.4},P+Vec{-1.63,.64,1.4},.28,Plastic);
            G.Rod(P+Vec{-1.95,.46,1.},P+Vec{-1.95,.65,1.41},.08,Ink,5);
        }
        G.Box(C+Vec{-1.75,0,-6.81},{1.54,20.27,5.23},Shadow,.33);
        G.Box(C+Vec{-2.56,0,-7.24},{.1,6.94,1.46},Screen);
        G.Box(C+Vec{-2.58,0,-5.27},{.11,11.37,.29},Vinyl);
        for (double S:{-1.,1.})
        {
            Button(C+Vec{-3.23,S*8.,-6.88},Forward*(-1.),1.34,1.23,Plastic);
            for (int J=0;J<3;++J)
                G.Box(C+Vec{-2.66,S*4.94,-6.8-J*.74},{.29,1.55,.49},Plastic);
        }
        G.Box(C+Vec{-2.61,0,-12.59},{1.14,17.92,4.85},Shadow,.17);
        G.Box(C+Vec{-3.17,0,-15.04},{1.12,17.9,.56},Black,.19);
    }

    void Dashboard(Vec C)
    {
        // C — уровень нижней кромки лобового стекла у передней грани панели.
        Pad(C+Vec{11.88,0,-12.7},{13.16,0.,0.},{0.,64.2,0.},{-1.65,0.,12.54},Plastic,5,8);
        Pad(C+Vec{11.,0,-27.},{11.58,0.,0.},{0.,59.1,0.},{-1.65,0.,13.26},Vinyl,5,6);
        for (double S:{-1.,1.})
        {
            Vent(C+Vec{-1.91,S*56.16,-10.25},4.3);
            for (int K=0;K<4;++K)
                G.Box(C+Vec{14.2+1.18*K,S*22.,-.36-.035*K},{.54,29.,.57},Vinyl);
        }
        // Кожух щитка и приборы в отдельных колодцах.
        Pad(C+Vec{4.95,-32.,-6.},{11.1,0.,0.},{0.,17.6,0.},{1.35,0.,11.38},Vinyl,3,8);
        Pad(C+Vec{-5.69,-32.,-6.},{1.1,0.,0.},{0.,16.2,0.},{0.,0.,9.67},Shadow,3,6);
        Dial(C+Vec{-7.11,-34.93,-5.53},5.72,36,-.82*Pi);
        Dial(C+Vec{-6.99,-25.74,-3.86},2.89,12,.26);
        Dial(C+Vec{-6.98,-22.29,-9.23},2.56,12,-.63);
        G.Box(C+Vec{-7.22,-34.93,-7.81},{.15,4.33,.95},Screen);
        for (int J=0;J<6;++J)
            G.Box(C+Vec{-6.64,-41.55+J*2.97,-12.76},{.37,1.19,.52},J==4 ? Red : Black);
        Centre(C+Vec{-3.2,0.,-17.49});
        const auto Box=C+Vec{-.7,37.91,-25.64};
        Pad(Box,{1.47,0.,0.},{0.,20.27,1.04},{-1.31,0.,10.51},Shadow,6);
        Pad(Box-Forward*.27,{1.61,0.,0.},{0.,19.96,1.04},{-1.31,0.,10.26},Vinyl,6);
        Pad(Box+Vec{-2.76,-.5,3.71},{.68,0.,0.},{0.,3.97,0.},{0.,0.,2.24},Shadow,3);
        G.Box(Box+Vec{-3.09,-.5,4.6},{1.5,6.1,1.66},Plastic,.64);
    }

    void Seat(Vec C)
    {
        const double In=C.Y<0. ? 1. : -1.;
        const auto Back=C+Vec{-21.,0.,24.};
        for (double S:{-1.,1.})
        {
            // Полозья, стойки подголовника и боковые валики с кантом.
            G.Box(C+Vec{0.,S*15.,-19.79},{43.,3.51,3.75},Graphite,.72);
            for (double End:{-1.,1.}) G.Box(C+Vec{End*14.,S*15.,-15.21},{5.,3.,8.73},Seal,.83);
            const auto Bar=Back+Vec{-6.,S*6.26,23.3};
            G.Rod(Bar,Bar+Vec{-1.,0.,11.},.61,Chrome,10);
            G.Rod(Bar,Bar+Vec{-.34,0.,3.79},1.12,Seal,10);
            Pad(Back+Vec{3.,S*17.9,-.11},{6.94,0.,1.63},{0.,4.65,0.},{-5.71,-S*1.9,23.22},Fabric,3,6);
            Pad(C+Vec{-.71,S*18.,-3.63},{20.,0.,.63},{0.,5.4,1.51*S},{0.,0.,6.54},Fabric,3,6);
            G.Rod(C+Vec{-15.,S*15.,.77},C+Vec{15.,S*15.,1.83},.17,Welt,6);
        }
        Pad(C+Vec{0.,0.,-7.39},{22.,0.,.86},{0.,22.58,0.},{0.,0.,6.48},Fabric,4,6);
        Pad(C+Vec{1.,0.,-2.26},{20.,0.,.81},{0.,15.51,0.},{0.,0.,3.22},Weave,5,6);
        Pad(Back,{5.74,0.,1.3},{0.,21.74,0.},{-5.58,0.,25.66},Fabric,4,6);
        Pad(Back+Vec{5.08,0.,.65},{2.26,0.,.55},{0.,14.54,0.},{-5.55,0.,22.87},Weave,4,6);
        Pad(Back+Vec{-6.46,0.,38.4},{6.2,0.,.71},{0.,12.43,0.},{-1.23,0.,9.44},Fabric,3,6);
        // Замок ремня закреплён на внутренней стороне салазок.
        const auto Lock=C+Vec{-10.,23.62*In,1.25};
        G.Rod(Lock-Up*13.,Lock,.92,Barrel,8);
        G.Box(Lock,{5.15,3.06,5.86},Seal,.81);
        G.Box(Lock+Vec{.67,0.,2.93},{2.93,2.46,.54},Red,.19);
    }

    void Bench(Vec C)
    {
        Pad(C-Up*5.8,{21.55,0.,.67},{0.,50.22,0.},{0.,0.,7.23},Fabric,5,6);
        Pad(C+Vec{-21.,0.,21.5},{7.,0.,1.67},{0.,50.22,0.},{-6.,0.,24.8},Fabric,5,6);
        for (double S:{-1.,1.})
        {
            Pad(C+Vec{1.69,26.5*S,-1.48},{18.78,0.,.75},{0.,17.1,0.},{0.,0.,3.61},Weave,4);
            Pad(C+Vec{-14.62,26.5*S,22.1},{2.22,0.,.43},{0.,17.24,0.},{-5.,0.,20.71},Weave,4);
            const auto Lock=C+Vec{-10.,S*9.3,2.04};
            G.Box(Lock,{4.63,3.06,4.56},Seal,.57);
            G.Box(Lock+Up*2.32,{3.,2.34,.54},Red,.17);
        }
    }

    void Pedals(Vec O)
    {
        for (int J=-1;J<=1;++J)
        {
            const auto PadAt=O+Vec{J==1 ? 4. : 0.,J*11.2,J==1 ? 2. : 0.};
            G.Rod(PadAt+Forward,PadAt+Vec{9.,0.,22.},.86,Barrel);
            Pad(PadAt,{1.16,0.,-.35},{0.,J==1 ? 2.43 : 3.86,0.},{1.76,0.,J==1 ? 6.2 : 4.},Seal,5);
            for (int K=-2;K<=2;++K)
            {
                const auto Line=PadAt+Vec{-1.22+.41*K,0.,1.32*K};
                G.Rod(Line-Right*2.2,Line+Right*2.2,.19,Graphite,6);
            }
        }
    }

    void Tunnel(Vec P)
    {
        Pad(P+Vec{-9.,0.,3.},{32.,0.,0.},{0.,7.43,0.},{0.,0.,6.87},Vinyl,4,6);
        G.Box(P+Vec{0.,0.,8.78},{16.,14.,3.54},Graphite,1.29);
        for (int J=0;J<4;++J)
        {
            const double D=6.91-J*1.16;
            Pad(P+Vec{-.66*J,0.,11.1+J*1.61},{D,0.,.55},{0.,D*.9,0.},{0.,0.,1.64},Seal,3);
        }
        G.Rod(P+Vec{-1.45,0.,15.},P+Vec{-3.65,0.,24.8},.94,Steel,12);
        Pad(P+Vec{-3.84,0.,25.15},{2.5,0.,.38},{0.,2.41,0.},{-.61,0.,3.56},Graphite,3,6);
        const auto Tip=P+Vec{-3.79,0.,28.55};
        G.Rod(Tip-Right*1.17,Tip+Right*1.17,.072,Ink,5);
        for (int J=-1;J<=1;++J)
            G.Rod(Tip+Vec{-.75,1.09*J,0.},Tip+Vec{.74,1.09*J,0.},.063,Ink,5);
        G.Rod(P+Vec{-35.,0.,6.},P+Vec{-18.,0.,14.6},1.37,Seal,12);
        G.Rod(P+Vec{-18.44,0.,14.37},P+Vec{-16.41,0.,15.38},.7,Chrome,10);
    }

    void Door(int Panel)
    {
        const auto Start=G.Out[1].Vertices.size();
        const bool Rear=Panel>=12;
        const double Side=Panel%2 ? 1. : -1.;
        const auto In=Right*(-Side);
        const double FrontEdge=Rear ? -35.8 : 72.,RearEdge=Rear ? -92.1 : -34.2;
        const double Half=(FrontEdge-RearEdge)*.5;
        const auto C=Vec{FrontEdge-Half,Side*67.18,63.};
        // Тыльная часть карты оканчивается над кромкой задней арки.
        Pad(C,{Half,0.,0.},{0.,2.55,0.},{0.,0.,26.3},Plastic,7,6);
        Pad(C+In*2.25+Up*6.,{Half*.84,0.,1.86},{0.,.97,0.},{0.,0.,15.52},Vinyl,4,6);
        Pad(C+In*2.46+Up*6.,{Half*.82,0.,1.86},{0.,.91,0.},{0.,0.,15.22},Fabric,4,6);
        const auto Arm=C+In*4.32;
        Pad(Arm,{Half*.77,0.,1.87},In*3.54,{0.,0.,4.08},Plastic,3,6);
        Pad(Arm+Vec{Half*.15,0.,3.76},{Half*.48,0.,1.04},In*3.44,{0.,0.,1.25},Graphite,4);
        Pad(Arm+Vec{-Half*.05,0.,4.56},{5.6,0.,.49},In*1.97,Up*.88,Shadow,4);
        if (!Rear)
        {
            for (int K=0;K<2;++K)
                G.Box(Arm+Vec{15.+K*3.77,0.,5.33},{2.92,2.66,1.19},Seal,.33);
            const auto Speaker=C+In*3.21+Vec{Half*.68,0.,-12.92};
            Button(Speaker,In,8.21,2.12,Vinyl,28);
            for (int J=-7;J<=7;++J)
            {
                const auto Middle=Speaker+In*.13+Up*(J*.96);
                const auto D=Forward*std::sqrt(7.28*7.28-J*J*.96*.96);
                G.Rod(Middle-D,Middle+D,.12,Seal,5);
            }
        }
        const auto Pull=C+In*4.38+Vec{Half*.52,0.,14.87};
        Button(Pull,In,4.33,2.95,Graphite,24);
        Button(Pull+In*.19,In,3.63,.57,Shadow,22);
        G.Rod(Pull+In*.53-Forward*2.9,Pull+In*.53+Forward*2.8+Up*.51,.61,Plastic,10);
        // Срез повторяет штамповку над аркой. Деформируем обивку
        // вместе с основанием и переносим нормаль обратной матрицей.
        if (Rear) for (auto K=Start;K<G.Out[1].Vertices.size();++K)
        {
            auto& V=G.Out[1].Vertices[K];
            const auto [X,Y,Z]=Niva::Point(V);
            const double U=std::clamp((X+92.1)/27.,0.,1.),W=std::clamp((Z-59.)/30.,0.,1.);
            const double Left=1.-U*U*(3.-2.*U),High=W*W*(3.-2.*W);
            const double DX=1.+6.*U*(1.-U)*High,DZ=-5.4*W*(1.-W)*Left;
            const auto N=Vec{V.Normal[0]/DX,V.Normal[1],V.Normal[2]-V.Normal[0]*DZ/DX}.Unit();
            V.Position[0]=float(X-27.*Left*High);
            V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
        }
    }
};

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if (Panel>0 && (Panel<10 || Panel>13)) return true;
    Cabin C;
    if (Panel<=0)
    {
        C.Dashboard({54.,0.,90.});
        for (double S:{-1.,1.}) C.Seat({0.,S*32.,48.});
        C.Bench({-84.,0.,48.});
        C.Pedals({66.,-32.,34.});
        C.Tunnel({14.,0.,25.});
        for (double S:{-1.,1.}) C.G.Box({44.,S*32.,25.71},{53.,42.,1.56},Felt,.56);
    }
    for (int K=10;K<14;++K) if (Panel==-1 || Panel==K) C.Door(K);
    auto& Piece=C.G.Out[1];
    if (!C.G.Valid || Piece.Indices.empty()) return false;
    std::size_t I=0;
    while (I<Parts.size() && Parts[I].Material!=1) ++I;
    if (I==Parts.size())
    {
        Storage.push_back(std::move(Piece));
        Parts.push_back(Storage.back().View(1));
    }
    else
    {
        auto& M=Storage[I];
        const auto Base=std::uint32_t(M.Vertices.size());
        M.Vertices.insert(M.Vertices.end(),Piece.Vertices.begin(),Piece.Vertices.end());
        M.Indices.reserve(M.Indices.size()+Piece.Indices.size());
        for (auto Index:Piece.Indices) M.Indices.push_back(Index+Base);
        Parts[I]=M.View(1);
    }
    return true;
}
}
