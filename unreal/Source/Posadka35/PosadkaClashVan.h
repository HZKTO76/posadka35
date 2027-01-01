// №92. ТАЗ конвойной службы. Кузов неподвижен относительно осей,
// только лист левого борта подменяется после удара. Сантиметры UE.
#pragma once
#include "PosadkaSoundcheckVan.h"

namespace PosadkaClash::Van
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaMedic::Van;
constexpr Finish Enamel{0x797f80,.38f,.32f},Ink{0x081e50,.34f,.19f},
    Paper{0xd7dfdf,.41f,.07f},Zinc{0x485154,.45f,.59f},Dark{0x111a1f,.64f,.18f},
    CabinPaint{0x68736e,.52f,.16f},Cloth{0x1a252d,.82f,.02f},
    Border{0x384346,.71f,.09f},Glow{0xe9e6cd,.18f,.06f},Scuff{0x9e886e,.71f,.24f};
inline void Paint(Mesh& M)
{
    for (auto& V:M.Vertices)
    {
        const unsigned Code=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
        Finish F;
        switch (Code)
        {
        case Band.RGB:F=Ink;break;
        case Cream.RGB:F=Enamel;break;
        case Roof.RGB:F={0x676d6b,.43f,.23f};break;
        case Lower.RGB:F=Zinc;break;
        case Lining.RGB:F=CabinPaint;break;
        default:continue;
        }
        V.Color[0]=std::uint8_t(F.RGB>>16);V.Color[1]=std::uint8_t(F.RGB>>8);V.Color[2]=std::uint8_t(F.RGB);
        V.UV[0]=-12.f-F.Rough;V.UV[1]=-12.f-F.Metal;
    }
}

inline void Number(Mesh& M,Point P)
{
    Pad(M,P,52.,11.,.38,.94,Paper);
    Pad(M,Plus(P,{.34,0.,0.}),51.4,10.4,.19,.77,Ink);
    Type(M,Plus(P,{.59,5.5,0.}),U"О 3301",6.35,Paper);
    Type(M,Plus(P,{.59,-19.,.42}),U"35",4.9,Paper);
    Stroke(M,Plus(P,{.58,-13.3,0.}),.08,.28,9.57,Paper);
    for (double Y:{-24.,24.}) Pad(M,Plus(P,{.51,Y,0.}),1.17,1.17,.29,.585,Steel);
}
inline void Grate(Mesh& M,Point P,double W,double H)
{
    Pad(M,P,W,H,.82,3.84,Dark,5);
    Pad(M,Plus(P,{.76,0.,0.}),W-2.9,H-2.9,.63,3.1,Zinc,5);
    Pad(M,Plus(P,{1.32,0.,0.}),W-4.7,H-4.7,.25,2.4,Tint,5);
    for (double Z:{-1.,1.}) Pad(M,Plus(P,{1.54,0.,Z*(H*.5-3.3)}),W-5.,1.8,1.1,.86,Trim);
    const int Count=int((W-8.)/10.);
    for (int I=-Count;I<=Count;++I)
        Tube(M,Dark,.59,12,0.,{{P.X+2.,P.Y+I*5.,P.Z-H*.5+2.93},{P.X+2.,P.Y+I*5.,P.Z+H*.5-2.93}});
    Tube(M,Steel,.37,10,0.,{{P.X+2.49,P.Y-W*.5+1.,P.Z},{P.X+2.49,P.Y+W*.5-1.,P.Z}});
    for (double U:{-1.,1.}) for (double Z:{-1.,1.})
        Pad(M,Plus(P,{1.19,U*(W*.5-2.7),Z*(H*.5-2.7)}),1.04,1.04,.41,.52,Nickel);
}

// Гофры сечения включены в поверхность листа. Обе стороны штампуются
// раздельно, чтобы выступы не просвечивали в салон.
inline double Fold(double X,double Z)
{
    const double U=X+30.,H=std::max(0.,Z-74.);
    const double Radius=std::hypot(U/(U<0. ? 38.:58.),H/64.);
    const double T=std::clamp((Radius-.12)/.88,0.,1.);
    return 1.-T*T*(3.-2.*T);
}
inline Point Metal(double X,double Z,double Lift,bool Hit)
{
    const auto Ridge=[](double D){return std::exp(-D*D);};
    const double U=X+30.,H=Z-74.;
    const double B=Hit ? Fold(X,Z):0.;
    const double Main=1.15*Ridge((Z-100.4)/1.25)+.63*Ridge((Z-93.)/.84);
    const double Rib=1.23*Ridge((Z-41.)/2.15);
    const double Buckle=2.36*Ridge((H+9.+.32*U)/3.1)-3.17*Ridge((H+18.+.39*U)/2.1)
        -2.77*Ridge((U-12.+.43*H)/3.4)-2.31*Ridge((U+14.-.19*H)/2.6)
        +1.37*Ridge((H-5.+.34*U)/2.37);
    return {X+6.*B,-95.-Main-Rib-Lift+B*(15.+Buckle),Z};
}
inline void Sheet(Mesh& M,bool Hit,double X0,double X1,double Z0,double Z1,Finish F,int N,int K)
{
    const auto Ix=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=K;++J) for (int I=0;I<=N;++I)
    {
        const double X=X0+(X1-X0)*I/N,Z=Z0+(Z1-Z0)*J/K;
        const auto P=Metal(X,Z,0.,Hit);
        const auto DX=Minus(Metal(X+.013,Z,0.,Hit),Metal(X-.013,Z,0.,Hit));
        const auto DZ=Minus(Metal(X,Z+.013,0.,Hit),Metal(X,Z-.013,0.,Hit));
        M.Add(P,Unit(Cross(DX,DZ)),F);
        if (I && J)
        {
            const auto A=Ix+(J-1)*(N+1)+I-1,B=A+N+1;
            M.Indices.insert(M.Indices.end(),{A,B,A+1,B,B+1,A+1});
        }
    }
}
// Стальная обшивка внутри и край порога. Крепёж удерживает внутренний
// лист на раме. Он следует за центром вмятины только на часть глубины.
inline void Liner(Mesh& M,bool Hit)
{
    const auto At=[&](double X,double Z)
    {
        const double K=Hit ? Fold(X,Z):0.;
        return Point{X+2.1*K,-82.+8.5*K,Z};
    };
    for (int I=0;I<=30;++I) for (int J=0;J<=33;++J)
    {
        const double X=-69.5+3.*J,Z=39.+I*3.3;
        const auto N=Unit(Cross(Minus(At(X,Z+.01),At(X,Z-.01)),Minus(At(X+.01,Z),At(X-.01,Z))));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(At(X,Z),N,CabinPaint);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-35,K-34,K-1,K-1,K-34,K});
    }
    for (int I=0;I<=66;++I)
    {
        const double X=-69.5+1.5*I;
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(Metal(X,39.,0.,Hit),{0.,0.,-1.},Zinc);
        M.Add(At(X,39.),{0.,0.,-1.},Zinc);
        if (I) M.Indices.insert(M.Indices.end(),{K-2,K,K-1,K-1,K,K+1});
    }
    for (int I=0;I<=33;++I)
    {
        const double X=-69.5+3.*I;
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(At(X,61.92),{0.,0.,1.},Floor);
        M.Add({X,-72.26,61.92},{0.,0.,1.},Floor);
        if (I) M.Indices.insert(M.Indices.end(),{K-2,K-1,K,K-1,K+1,K});
    }
}

// Тонкие обдиры идут вдоль фактического сгиба, вплоть до кромки порога.
inline void Scrapes(Mesh& M)
{
    for (int I=0;I<21;++I)
    {
        const double A=-41.+16.*std::sin(2.71*I),W=7.+14.*(1.+std::cos(4.31*I));
        const double H=I<6 ? 43.+.68*I:55.+1.46*(I-6);
        for (int J=0;J<=48;++J)
        {
            const double T=J/48.,X=A+W*T;
            const double Z=H-(.124+.08*std::sin(I*2.1))*(X+30.)+.078*std::sin(J*.79+I);
            const double R=.017+(.054+.035*(I%5))*std::sin(Pi*T)*(1.+.56*std::sin(I+J*1.2));
            const auto K=Mesh::Index(M.Vertices.size());
            for (double D:{-R,R})
            {
                const auto P=Metal(X,Z+D,.19,true);
                const auto U=Minus(Metal(X+.02,Z+D,0.,true),Metal(X-.02,Z+D,0.,true));
                const auto V=Minus(Metal(X,Z+D+.02,0.,true),Metal(X,Z+D-.02,0.,true));
                M.Add(P,Unit(Cross(U,V)),I%3==0 ? Scuff:I%3==1 ? Dark:Nickel);
            }
            if (J) M.Indices.insert(M.Indices.end(),{K-2,K-1,K,K-1,K+1,K});
        }
    }
}

inline void Flank(Mesh& M,double S)
{
    const auto K=M.Vertices.size();
    // В нижней части вырез между арками. Левый лист сделан отдельной секцией.
    const double A=S<0. ? 29.5:-69.5;
    Shell(M,{51.,-(A+69.5)*.5*S,65.},Axis::Back,69.5-A,52.,44.,1.33,Enamel,3,.31);
    const auto Run=[&](double L,double R)
    {
        const double U=-(L+R)*S*.5;
        Shell(M,{85.,U,111.},Axis::Back,R-L,42.,10.,.63,Enamel,3,.16);
        Stroke(M,{95.07,U,114.},.17,R-L,22.,Ink);
        Pad(M,{94.89,U,100.36},R-L,2.3,1.24,.94,Enamel);
        Pad(M,{94.94,U,93.},R-L,1.27,.7,.62,Zinc);
    };
    if (S<0.) {Run(-194.,-69.5);Run(29.5,194.);}
    else Run(-194.,194.);
    Shell(M,{85.,79.*S,169.},Axis::Back,230.,62.,10.,1.2,Enamel,4,.27);
    if (S<0.)
    {
        Stroke(M,{90.,131.75*S,134.},10.,124.5,8.,Enamel);
        Stroke(M,{90.,-32.75*S,134.},10.,6.5,8.,Enamel);
    }
    else Stroke(M,{90.,79.*S,134.},10.,230.,8.,Enamel);
    for (double X:{-141.,-38.}) Grate(M,{94.92,-X*S,172.},78.,27.);
    for (double Z:{128.,130.}) Stroke(M,{95.2,-112.*S,Z},.23,163.,.64,Ink);
    Type(M,{95.24,129.*S,114.},U"КОНВО ",13.1,Paper);
    const double L=129.*S-31.57;
    for (double D:{-1.,1.}) Stroke(M,{95.24,L+D*3.93,114.},.11,1.96,14.4,Paper);
    Tube(M,Paper,1.,10,0.,{{95.27,L+4.,107.5},{95.27,L-4.,120.52}});
    Tube(M,Paper,.79,9,1.8,{{95.23,L+2.7,123.5},{95.23,L,121.95},{95.23,L-2.7,123.5}});
    Type(M,{95.24,-112.*S,114.},U"О 3301",12.6,Paper);
    Type(M,{95.17,-112.*S,87.},U"ХАРОВСК",6.4,Ink);
    FaceOut(M,K,S);
}

inline void SeatRow(Mesh& M,double S)
{
    Shell(M,{-131.,61.5*S,95.2},Axis::Top,41.,77.,3.,1.22,Zinc);
    Shell(M,{-131.,61.5*S,98.1},Axis::Top,40.,76.,7.9,4.2,Cloth,6,2.57);
    for (double X:{-159.,-103.})
    {
        Tube(M,Zinc,1.62,14,3.8,{{X,47.*S,96.},{X,47.*S,64.},{X,66.*S,64.},{X,66.*S,96.}});
        for (double Y:{47.,66.}) Shell(M,{X,Y*S,62.},Axis::Top,6.,7.,1.17,1.21,Dark);
    }
    const auto Start=M.Vertices.size();
    Shell(M,{85.,131.*S,131.},Axis::Face,76.,45.,5.,3.54,Cloth,6,1.6);
    for (int I=-3;I<=3;++I)
    {
        const double U=131.*S+9.6*I;
        Shell(M,{80.34,U,131.},Axis::Face,9.4,42.5,.89,3.33,Dark,4,.38);
        Shell(M,{79.62,U,131.},Axis::Face,9.1,42.3,.37,3.33,Cloth,4,.12);
    }
    for (double U:{95.,167.}) for (double Z:{112.,150.})
        Shell(M,{80.43,U*S,Z},Axis::Face,1.61,1.61,.94,.805,Steel);
    FaceOut(M,Start,S);
    Tube(M,Steel,1.3,18,5.,{{-169.,72.*S,107.5},{-169.,46.*S,107.5},
        {-169.,46.*S,158.5},{-169.,84.*S,158.5}});
    for (double Z:{111.,155.}) Shell(M,{-169.,46.*S,Z},Axis::Top,3.22,3.22,2.,1.61,Zinc,5,.29);
}

inline void Cell(Mesh& M)
{
    Shell(M,{-90.,0.,58.},Axis::Top,145.,249.,4.,.74,Floor);
    Shell(M,{-90.,76.7,58.},Axis::Top,9.,249.,4.,.68,Floor);
    Shell(M,{-132.,-76.7,58.},Axis::Top,9.,124.,4.,.68,Floor);

    for (int I=-11;I<=11;++I)
        Stroke(M,{-90.,3.42*I,61.97},243.,.92,.1,Dark);
    Shell(M,{34.25,0.,134.},Axis::Back,174.,152.,4.3,4.21,CabinPaint,4,.64);
    const auto Partition=M.Vertices.size();
    Grate(M,{-34.38,0.,165.},86.,35.);
    for (double S:{-1.,1.})
    {
        Pad(M,{-34.31,62.*S,135.},3.67,142.,1.86,1.32,Zinc);
        for (int I=0;I<5;++I)
            Pad(M,{-34.34,42.*S,98.+4.9*I},22.,2.27,.74,.87,Dark);
    }
    FaceOut(M,Partition,0.);
    for (double S:{-1.,1.})
    {
        Shell(M,{-115.,68.*S,61.78},Axis::Top,31.,96.,30.,2.94,Border,4,1.46);
        Shell(M,{-132.,83.9*S,62.},Axis::Top,2.7,125.,142.,1.06,CabinPaint);
        Shell(M,{-199.,79.*S,60.},Axis::Top,7.4,19.,148.,2.26,CabinPaint);
        Shell(M,{-209.,76.75*S,62.},Axis::Top,3.6,4.4,146.,1.75,Gasket);
        Shell(M,{-6.5,82.9*S,196.},Axis::Top,8.98,377.,14.12,3.1,Border,5,.97);
        for (double X:{-188.,-90.,16.})
            Shell(M,{X,81.2*S,X<0. ? 91.:138.},Axis::Top,2.52,3.8,X<0. ? 105.:58.,1.22,Zinc);
        Shell(M,{-73.,83.*S,128.7},Axis::Top,3.,70.,79.9,1.46,CabinPaint);
        SeatRow(M,S);
        const auto K=M.Vertices.size();
        for (double X:{-141.,-38.})
        {
            const bool Short=S<0. && X>-80.;
            Shell(M,{83.21,-X*S,Short ? 169.:149.},Axis::Face,97.,Short ? 66.:106.,1.2,3.71,CabinPaint,5,.41);
            for (double Z:{102.,151.,197.}) for (double U:{-44.,44.})
                if (!Short || Z>136.) Shell(M,{82.23,-X*S+U,Z},Axis::Face,1.42,1.42,.71,.71,Steel);
        }
        FaceOut(M,K,S);
        const auto B=M.Vertices.size();
        for (double X:{-141.,-38.}) Grate(M,{-82.12,X*S,172.},78.,27.);
        FaceOut(M,B,-S);
        for (double X:{-144.,-31.})
        {
            Shell(M,{X,56.*S,210.},Axis::Bottom,13.6,63.2,1.63,5.3,Dark,6,.69);
            Shell(M,{X,56.*S,208.52},Axis::Bottom,10.6,60.,2.14,4.8,Glow,6,1.21);
            for (int I=-3;I<=3;++I)
                Tube(M,Zinc,.28,8,1.73,{{X+8.*I,62.*S,208.9},{X+8.*I,61.*S,206.},
                    {X+8.*I,51.*S,206.},{X+8.*I,50.*S,208.9}});
        }
        Tube(M,Border,1.24,14,3.,{{-186.,67.*S,210.},{-186.,67.*S,198.},
            {23.,67.*S,198.},{23.,67.*S,210.}});
    }
    Shell(M,{-207.8,0.,61.91},Axis::Top,148.,4.9,.09,.57,Zinc);
    for (int I=-8;I<=8;++I) Shell(M,{-207.8,8.68*I,61.95},Axis::Top,1.51,1.51,.14,.755,Nickel);
    Shell(M,{-234.4,0.,27.},Axis::Top,108.,21.2,4.,2.2,Zinc,5,.69);
    for (int J=-11;J<=11;++J)
        Stroke(M,{-234.4,J*4.4,30.94},18.3,2.9,.14,Dark);
    for (double S:{-1.,1.}) Tube(M,Trim,2.16,14,8.,{{-214.,42.*S,38.},{-227.,42.*S,38.},{-227.,42.*S,29.}});
}
}

inline Mesh Panel(bool Crushed=false)
{
    using namespace Detail;
    Mesh M;
    Sheet(M,Crushed,-69.5,29.5,39.,103.,Enamel,66,64);
    Sheet(M,Crushed,-69.5,29.5,103.,125.,Ink,66,15);
    Sheet(M,Crushed,-69.5,29.5,125.,138.,Enamel,66,9);
    Liner(M,Crushed);
    if (Crushed) Scrapes(M);
    return M;
}

inline Mesh Body()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{-2.,0.,30.},Axis::Top,88.,418.,19.5,4.3,Edge,3,.68);
    Shell(M,{21.,0.,48.},Axis::Top,88.,372.,12.,2.3,Floor);
    for (double D:{-1.,1.})
    {
        Tube(M,Edge,5.36,14,0.,{{115.*D,-65.,37.},{115.*D,65.,37.}});
        for (double S:{-1.,1.})
        {
            Corner(M,D,S,39.,103.,Cream);
            Corner(M,D,S,103.,125.,Band);
            Corner(M,D,S,125.,200.,Cream);
        }
        Side(M,D,false,false,true);
    }
    Cabin(M);
    Front(M,false,false,true);
    const auto Top=M.Vertices.size();
    Roofline(M);
    for (auto I=Top;I<M.Vertices.size();++I) M.Vertices[I].Position[2]+=11.2f;
    const auto Rear=M.Vertices.size();
    Ends(M);
    for (auto I=Rear;I<M.Vertices.size();++I)
        if (M.Vertices[I].Position[2]>195.f) M.Vertices[I].Position[2]+=10.f;
    Paint(M);
    // Увеличенная высота над головой. Переходная юбка полая, через
    // весь проход от задней перемычки до кабины остаётся 148 см.
    for (double D:{-1.,1.})
    {
        const double X=D>0. ? 181.:194.;
        if (D>0.) Shell(M,{X+10.,0.,204.6},Axis::Back,151.,11.6,10.,.64,Enamel);
        for (double S:{-1.,1.})
        {
            const auto K=M.Vertices.size();
            Corner(M,D,S,199.,210.13,Enamel);
            if (D>0.) for (auto J=K;J<M.Vertices.size();++J)
            {
                auto& P=M.Vertices[J].Position;
                P[0]+=float((P[2]-131.)*.19-13.);
            }
        }
        const auto K=M.Vertices.size();
        Shell(M,{85.,6.5*D,204.63},Axis::Back,375.,11.6,10.,.53,Enamel,4,.22);
        FaceOut(M,K,D);
    }
    Number(M,{215.95,0.,56.});
    Type(M,{214.28,0.,114.},U"ХАРОВСК",11.7,Paper);
    for (double S:{-1.,1.}) Flank(M,S);
    PosadkaSoundcheck::Van::Detail::Driver(M);
    Cell(M);
    return M;
}

inline Mesh Door(int Side)
{
    using namespace Detail;
    const double S=Side,Y=38.32*S;
    Mesh M;
    Shell(M,{.57,-Y,134.7},Axis::Back,73.98,144.3,3.5,1.86,Enamel,5,.64);
    Pad(M,{3.98,-Y,134.7},69.1,138.7,.49,2.16,Gasket);
    Pad(M,{4.43,-Y,134.7},67.3,137.,.65,2.14,CabinPaint,5);
    Grate(M,{5.02,-Y,170.},56.,31.);
    for (double H:{82.,97.,141.,195.})
        Pad(M,{5.03,-Y,H},45.,4.1,.57,1.94,Zinc,4);
    Tube(M,Steel,1.35,18,3.15,{{4.9,-62.*S,105.},{11.,-62.*S,105.},
        {11.,-62.*S,141.},{4.9,-62.*S,141.}});
    for (double Z:{105.,141.})
    {
        Pad(M,{4.94,-62.*S,Z},6.,12.,1.07,1.34,Dark,4);
        for (double H:{-3.93,3.93}) Pad(M,{5.95,-62.*S,Z+H},1.3,1.3,.79,.65,Nickel);
    }
    const auto Start=M.Vertices.size();
    Grate(M,{-.64,Y,170.},57.3,32.);
    Pad(M,{-.61,Y,114.},73.78,22.,.43,.84,Ink);
    Type(M,{-.12,Y,114.},Side<0 ? U"О 3301":U"35",10.21,Paper);
    if (Side>0) Number(M,{-.63,Y,82.});
    // Наружная тяга с двумя поворотными собачками и скобой рычага.
    const double U=69.4*S;
    Tube(M,Steel,1.24,16,0.,{{2.63,U,65.},{2.63,U,204.5}});
    for (double Z:{68.,94.,153.,201.})
    {
        Pad(M,{-.61,U,Z},8.54,5.6,1.07,1.12,Dark);
        Pad(M,{.32,U,Z},4.63,5.2,4.26,1.88,Zinc,5);
        for (double D:{-3.22,3.22}) Pad(M,{.32,U+D,Z},1.24,1.24,.68,.62,Nickel);
    }
    for (double Z:{65.,202.8}) Shell(M,{2.63,U,Z},Axis::Top,4.,7.,2.24,1.76,Trim);
    Pad(M,{-.61,U-15.*S,98.},12.44,7.6,1.47,1.84,Dark);
    Tube(M,Steel,.71,14,1.94,{{2.63,U,99.},{5.34,U,99.},{5.34,U-21.*S,99.}});
    Tube(M,Trim,1.37,14,0.,{{5.34,U-8.*S,99.},{5.34,U-21.03*S,99.}});
    Pad(M,{.76,U-15.*S,98.8},2.78,7.6,6.71,1.21,Zinc);
    Pad(M,{7.41,U-15.*S,98.8},2.18,2.18,.49,1.09,Nickel);
    for (double H:{76.,174.})
    {
        Pad(M,{-.6,4.1*S,H},7.9,4.71,1.46,.97,Steel);
        for (double Z:{-1.24,1.24})
            Pad(M,{.83,5.7*S,H+Z},1.31,1.31,.45,.655,Nickel,2);
    }
    Wear(M,-.51,Y,67.8,51.,4.16,27,39+Side);
    FaceOut(M,Start,0.);
    return M;
}
}
