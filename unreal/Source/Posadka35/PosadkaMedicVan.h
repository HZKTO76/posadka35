// №22, шасси для №47. Две отдельные створки, два варианта ступицы, кузов и стекло.
// См UE, X вперёд, Y вправо, точка привязки между осями на дороге.
// Детали отделаны в MI_1, прозрачная секция ветрового стекла отдельно.
#pragma once
#include "PosadkaMedicTrim.h"

namespace PosadkaMedic
{
namespace Van
{
// По наружному периметру штампованные углы R20. Захватываем откос
// стойки кабины и кромку красного пояса одним и тем же профилем.
inline void Corner(Mesh& M,double D,double S,double Z,double Top,Finish F)
{
    constexpr int Count=12;
    const auto Begin=Mesh::Index(M.Vertices.size());
    for (int I=0;I<=Count;++I)
    {
        const double A=Pi*.5*(I/double(Count));
        const Point N{D*std::cos(A),S*std::sin(A),0.};
        for (double H:{Z,Top})
        {
            const double Slope=D>0. ? std::max(0.,H-131.)*.19:0.;
            const double X=D*194.-Slope;
            M.Add({X+N.X*20.,S*75.+N.Y*20.,H},N,F);
            M.Add({X+N.X*10.,S*75.+N.Y*10.,H},Scale(N,-1.),Lining);
        }
        if (I)
        {
            const auto K=Begin+4*I;
            for (unsigned J:{0u,1u})
            {
                const auto A0=K-4+J,B0=K+J;
                const auto B1=(D*S>0.)!=bool(J) ? A0+2:B0;
                const auto B2=(D*S>0.)!=bool(J) ? B0:A0+2;
                M.Indices.insert(M.Indices.end(),{A0,B1,B2,B2,B1,B0+2});
            }
        }
    }
}

// Верхняя кромка и металлическая полка арки. Внутренний край остаётся
// за бортом пола, чтобы не мешать катить тележку по оси кузова.
inline void Wheelhouse(Mesh& M,double X,bool Steering)
{
    constexpr int Steps=36;
    const double Inner=Steering ? 44.:54.;
    for (int I=0;I<=Steps;++I)
    {
        const double A=Pi*I/Steps,C=std::cos(A),S=std::sin(A);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({95.,X+46.*C,91.},{1.,0.,0.},Cream);
        M.Add({95.,X+46.*C,37.+46.*S},{1.,0.,0.},Cream);
        M.Add({95.,X+46.*C,37.+46.*S},Unit({.86,-.5*C,-.5*S}),Lower);
        M.Add({96.6,X+43.*C,37.+43.*S},Unit({.98,-.2*C,-.2*S}),Lower);
        M.Add({95.,X+41.*C,37.+41.*S},Unit({.37,-.93*C,-.93*S}),Edge);
        M.Add({Inner,X+41.*C,37.+41.*S},{0.,-C,-S},Tread);
        if (I) for (auto J:{K,K+2,K+3,K+4})
            M.Indices.insert(M.Indices.end(),{J-6,J+1,J,J-6,J-5,J+1});
    }
    Pad(M,{Inner-4.15,X,66.},92.,52.,4.14,3.,Floor);
}

inline void Side(Mesh& M,double S,bool Transparent,bool Tour=false,bool Blank=false)
{
    // Передние форточки. На правой двери оставляем приоткрытое окно.
    const auto Begin=M.Vertices.size();
    const double Drop=S>0. ? 9.:2.;
    const auto Taper=[&](std::size_t Start)
    {
        for (auto K=Start;K<M.Vertices.size();++K)
        {
            auto& V=M.Vertices[K];
            const double T=std::clamp((-V.Position[1]*S-148.)/46.,0.,1.);
            const double H=std::max(0.,double(V.Position[2])-131.);
            V.Position[1]+=float(S*.19*T*H);
            auto& N=V.Normal;
            const auto Q=Unit({N[0],N[1]/(1.-.19*H/46.),N[2]-.19*S*T*N[1]});
            N[0]=float(Q.X); N[1]=float(Q.Y); N[2]=float(Q.Z);
        }
    };
    if (Transparent)
    {
        Shell(M,{91.8,-102.*S,165.-Drop*.5},Axis::Back,79.,64.-Drop,.44,2.6,Pane,4,.1);
        const auto Start=M.Vertices.size();
        Shell(M,{91.8,-163.71*S,165.},Axis::Back,40.58,64.,.43,2.6,Pane,4,.1);
        Taper(Start);
        FaceOut(M,Begin,S);
        return;
    }
    for (double D:{-115.,115.})
    {
        Wheelhouse(M,D,-S*D>0.);
        Pad(M,{57.,D+S*43.,32.},2.3,35.,33.,1.04,Tread);
    }
    if (!Blank) Shell(M,{51.,0.,65.},Axis::Back,139.,52.,44.,1.8,Cream,3,.55);
    for (double U:{-177.5,177.5})
        Shell(M,{53.,U,65.},Axis::Back,33.,52.,42.,1.6,Cream,3,.55);
    if (!Blank)
    {
        for (int I=0;I<4;++I)
            Pad(M,{95.,-S*26.,55.+I*2.68},54.,1.62,.49,.78,Lower,3);
        // Лонжерон с пробками, ступенька у кабины, водосточные отбортовки.
        Shell(M,{86.,0.,39.2},Axis::Back,128.,4.4,10.,1.07,Edge,3,.4);
        for (int I=-2;I<=2;++I) Pad(M,{95.9,I*27.,39.2},1.4,1.4,.29,.7,Nickel,2);
    }
    Shell(M,{88.,-55.*S,41.8},Axis::Back,29.,5.,8.8,1.8,Steel,3,.71);
    for (int I=-4;I<=4;++I) Stroke(M,{94.,(55.+I*2.87)*-S,44.43},4.,1.7,.42,Gasket);
    if (!Blank)
    {
        Shell(M,{85.,0.,111.},Axis::Back,388.,42.,10.,1.1,Cream,3,.17);
        Stroke(M,{95.08,0.,114.},.19,388.,22.,Band);
        Pad(M,{95.,0.,100.3},387.,2.4,1.27,.87,Cream);
        Pad(M,{95.,0.,93.},387.,1.26,.72,.62,Lower);
        Shell(M,{85.,79.*S,165.7},Axis::Back,230.,69.9,10.,1.1,Cream,3,.17);
    }
    Shell(M,{85.,-47.*S,165.7},Axis::Back,24.,69.9,10.,1.4,Cream,3,.17);
    const auto Front=M.Vertices.size();
    Shell(M,{85.,-188.*S,165.7},Axis::Back,12.,69.9,10.,1.4,Cream,3,.21);
    Taper(Front);
    Shell(M,{85.,-110.*S,198.8},Axis::Back,147.,5.1,10.,1.7,Cream,3,.44);
    if (!Blank) for (double X:{-142.,-45.})
    {
        const double Y=-X*S;
        // Матовое стекло ниже форточки скрывает салон с улицы.
        Pad(M,{94.9,Y,164.},89.,58.,1.13,8.7,Gasket,6);
        Pad(M,{96.,Y,164.},85.,54.,.36,7.,Frost,6);
        Pad(M,{96.26,Y,181.},84.6,19.45,.26,6.9,Tint,6);
        Pad(M,{96.39,Y,171.7},85.9,1.63,.46,.63,Edge,2);
        Pad(M,{96.46,Y+16.*S,181.},1.31,18.9,.38,.63,Trim,2);
        Pad(M,{96.68,Y+16.*S,175.},4.,2.55,.29,.65,Edge,2);
        Shell(M,{85.1,Y,164.},Axis::Face,87.,57.,1.29,7.,Gasket,4);
        Shell(M,{83.85,Y,164.},Axis::Face,84.,54.,.32,5.6,Frost,4);
    }
    // Проём кабины с уплотнителем, поворотной форточкой и запором.
    for (double Y:{59.,142.})
        Pad(M,{88.,-Y*S,164.},3.34,64.4,7.5,1.6,Gasket);
    for (double H:{132.,196.})
        Pad(M,{88.,-118.*S,H},H>160 ? 119.:130.,2.8,7.5,1.1,Gasket);
    Pad(M,{95.5,-142.*S,143.},4.,2.1,.64,.87,Steel,3);
    const auto Post=M.Vertices.size();
    Pad(M,{87.7,-182.*S,164.},3.8,64.2,7.9,1.49,Gasket);
    Taper(Post);
    for (double X:{44.,-93.}) if (!Blank || X>0.)
        Pad(M,{95.27,-X*S,143.},.51,105.7,.26,.24,Edge,2);
    for (double X:{54.,-86.}) if (!Blank || X>0.)
    {
        const double Y=-X*S;
        Pad(M,{95.1,Y,97.},13.,4.31,.46,1.61,Edge);
        Tube(M,Nickel,.68,8,0.,{{96.24,Y-4.8,97.},{96.24,Y+4.8,97.}});
        for (double D:{-4.4,4.4}) Pad(M,{95.3,Y+D,97.},1.46,1.46,1.01,.73,Steel,2);
        Pad(M,{95.15,Y,90.6},2.1,2.1,.61,1.05,Steel);
    }
    for (double H:{110.,184.})
    {
        Pad(M,{95.21,-179.*S+(H>150 ? 7.3*S:0.),H},5.,5.21,.64,.46,Lower,2);
        for (double J:{-1.,1.})
            Pad(M,{95.77,-179.*S+(H>150 ? 7.3*S:0.)+1.32*J,H},1.02,1.02,.46,.51,Steel,2);
    }
    Wear(M,95.57,-88.*S,95.16,10.,1.68,13,23+int(S));
    Wear(M,95.08,52.,45.7,29.,3.92,30,65+int(S));
    Wear(M,95.08,-177.,48.1,24.,6.4,36,52+int(S));
    if (!Blank) Pad(M,{95.37,-16.*S,144.},.54,102.,.22,.26,Edge,2);
    for (double X:{-170.,172.})
    {
        Pad(M,{95.,-X*S,85.8},7.2,3.91,1.1,1.57,Gasket);
        Pad(M,{96.,-X*S,85.8},6.52,3.38,.74,1.32,Indicator);
    }
    if (!Blank && S<0.)
    {
        Pad(M,{95.,38.,83.1},20.,14.4,.46,2.35,Gasket);
        Pad(M,{95.44,38.,83.1},19.1,13.47,.45,2.14,Cream);
        Pad(M,{95.8,43.2,83.1},2.7,2.7,.71,1.35,Steel);
    }
    if (!Blank)
    {
        Type(M,{95.21,86.*S,114.},Tour ? U"БПАН   ХАРОВСК":U"СКОРАЯ ПОМОЩЬ",13.1,Letter);
        Type(M,{95.21,-110.*S,114.},Tour ? U"ЗВУК":U"103",14.1,Letter);
        Type(M,{95.08,-104.*S,87.05},U"ХАРОВСК",6.8,Band);
    }
    FaceOut(M,Begin,S);
    Tube(M,Edge,1.13,10,3.,{{170.,94.*S,136.},{168.,103.*S,142.},{165.,103.*S,173.},{165.,93.*S,176.}});
    Shell(M,{165.,103.*S,157.},Axis::Face,15.9,28.,4.7,3.6,Horn,5,1.45);
    Shell(M,{160.41,103.*S,157.},Axis::Face,14.1,25.61,.53,3.1,Mirror,6,.18);
}

// Две стойки за боковыми спинками и мягкие подголовники.
inline void Bucket(Mesh& M,double Y)
{
    Shell(M,{119.,Y,91.45},Axis::Top,44.,48.,2.42,2.,Edge);
    Shell(M,{120.,Y,93.62},Axis::Top,51.3,48.,6.,4.4,Horn,5,2.12);
    Shell(M,{95.,Y,126.},Axis::Face,49.,59.,8.74,5.6,Seat,5,2.31);
    for (double Side:{-1.,1.})
    {
        const double X=Y+Side*22.3;
        Shell(M,{98.,X,123.},Axis::Face,6.,51.5,8.8,2.81,Horn,5,1.);
        Tube(M,Steel,.78,8,0.,{{91.,Y+9.1*Side,150.},{91.,Y+9.1*Side,164.}});
    }
    Shell(M,{95.,Y,164.},Axis::Face,33.,15.,8.85,5.41,Seat,5,3.);
}

inline void Cabin(Mesh& M)
{
    // Посадка Утюга в штатной позе Drive — компонент в (112,−49,86).
    Shell(M,{116.,0.,80.},Axis::Top,178.,163.,11.9,3.,Floor,4,.83);
    for (double S:{-1.,1.}) Bucket(M,49.*S);
    // Сервисная крышка мотора между сиденьями, манжета и рычаг.
    Shell(M,{115.,0.,91.48},Axis::Top,40.,114.,31.,9.,Horn,5,5.8);
    Shell(M,{114.,0.,121.1},Axis::Top,39.,102.,3.4,8.,Seat,4,1.4);
    Tube(M,Rubber,1.45,11,3.,{{141.,-9.,123.},{137.,-11.,135.},{131.,-13.,138.}});
    Shell(M,{131.,-13.,136.8},Axis::Top,5.,5.,5.7,2.5,Bakelite,5,1.6);
    Shell(M,{212.,0.,134.},Axis::Face,170.,20.,18.,4.2,Edge,4,1.5);
    Shell(M,{196.,0.,141.},Axis::Face,164.,9.4,9.67,3.7,Horn,5,2.1);
    for (double Y:{-62.,-47.,-32.})
    {
        Disk(M,{194.21,Y,133.},5.94,2.,Gasket);
        Disk(M,{192.31,Y,133.},5.29,.27,Steel);
        Disk(M,{192.11,Y,133.},4.97,.28,Felt);
        Tube(M,Letter,.22,6,0.,{{191.7,Y,133.},{191.7,Y-2.,136.}});
    }
    for (int I=0;I<4;++I)
        Disk(M,{194.14,8.*I-6.,133.},1.9,3.47,I==1 ? Band:Bakelite);
    // Обод с наклонной осью. Верхний сектор уходит к водителю.
    constexpr double X=152.6,Y=-49.,Z=147.,R=17.76,S=.514135992,C=.857708681;
    Tube(M,Trim,2.73,14,0.,{{195.,Y,134.8},{X,Y,Z}});
    const auto Start=M.Vertices.size();
    for (int I=0;I<=48;++I)
    {
        const double A=I*Pi/24.,U=std::cos(A),V=std::sin(A);
        for (unsigned J=0;J<10;++J)
        {
            const double B=J*Pi/5.,H=std::cos(B),D=std::sin(B);
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({X+1.42*D,Y+U*(R+1.42*H),Z+V*(R+1.42*H)},{D,U*H,V*H},Rubber);
            if (I)
            {
                const auto L=K-J+(J+1)%10;
                M.Indices.insert(M.Indices.end(),{K-10,L-10,K,K,L-10,L});
            }
        }
    }
    for (double B:{-.08,Pi+.08,Pi*1.5})
        Tube(M,Horn,1.94,10,0.,{{X,Y,Z},{X,Y+17.41*std::cos(B),Z+17.41*std::sin(B)}});
    Disk(M,{X+2.,Y,Z},6.85,5.,Horn,7);
    Disk(M,{X-2.85,Y,Z},4.92,.66,Edge,8);
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const double U=P==V.Position ? X:0.,H=P==V.Position ? Z:0.;
            const double A=P[0]-U,B=P[2]-H;
            P[0]=float(U+A*C-B*S); P[2]=float(H+A*S+B*C);
        }
    }
    Tube(M,Gasket,.82,9,0.,{{194.,0.,201.},{186.,0.,192.}});
    Shell(M,{186.,0.,191.},Axis::Face,24.,7.45,2.31,1.74,Horn);
    Shell(M,{183.74,0.,191.},Axis::Face,22.,6.12,.26,1.64,Mirror);
}

inline void Compartment(Mesh& M,bool Tour=false)
{
    // Пол до перегородки. Свободный коридор проходит между арками.
    Shell(M,{-91.5,0.,59.},Axis::Top,106.,247.,3.,.54,Floor,2,.16);
    Shell(M,{34.25,0.,131.},Axis::Back,174.,141.,4.3,4.21,Lining,4,.64);
    Shell(M,{34.45,0.,162.},Axis::Face,82.,48.,1.38,7.18,Gasket,5);
    Shell(M,{33.14,0.,162.},Axis::Face,78.,44.,.54,6.81,Tint,5);
    Shell(M,{32.64,0.,162.},Axis::Face,1.81,44.,.64,.71,Steel);
    for (double S:{-1.,1.})
    {
        const double Y=67.4*S;
        // Свод закрывает арку сверху, у пола — только тонкая стенка.
        Shell(M,{-89.,Y,79.8},Axis::Top,33.,239.,5.5,2.31,Floor,3,.76);
        Shell(M,{-89.,52.76*S,61.8},Axis::Top,3.4,239.,18.35,1.59,Floor,3,.3);
        Shell(M,{-115.,Y,84.94},Axis::Top,33.45,87.,2.3,1.12,Lining);
        Tube(M,Steel,1.32,12,4.2,{{-189.,77.*S,201.},{-189.,77.*S,192.},
            {22.,77.*S,192.},{22.,77.*S,201.}});
        for (double U:{-157.,-56.})
        {
            Shell(M,{U,52.*S,201.04},Axis::Bottom,9.,64.,2.4,3.86,Steel);
            Shell(M,{U,52.*S,198.82},Axis::Bottom,7.4,62.,1.02,3.5,Lamp);
        }
    }
    // Мягкая скамья с ремнями и отдельный поручень над ней.
    Shell(M,{-99.,69.,86.86},Axis::Top,34.4,170.,10.64,3.5,Seat,5,2.36);
    for (int I=0;I<3;++I)
    {
        const double X=-154.+I*55.;
        Shell(M,{X,80.,96.},Axis::Top,10.,52.5,38.,4.75,Seat,4,1.84);
        // Защёлки по внешним краям спинок, вне дуги опускания сумки.
        const double Lock=X+(I==0 ? -23.:23.);
        Shell(M,{Lock,73.29,101.},Axis::Top,4.,4.4,30.,1.34,Gasket);
        Shell(M,{Lock,72.,107.},Axis::Top,3.1,6.,5.37,1.28,Nickel);
    }
    if (Tour) return;
    // Шкаф перевязки и две защёлки на каждом ящике, привязанные к борту.
    const auto Start=M.Vertices.size();
    Shell(M,{-84.,-81.,132.},Axis::Back,190.,92.,29.3,3.43,Lining,3,1.08);
    for (int I=0;I<3;++I)
    {
        const double Y=-143.+I*62.;
        for (double H:{109.,154.})
        {
            Pad(M,{-54.9,Y,H},61.1,43.3,1.08,1.2,Floor,2);
            Pad(M,{-53.9,Y,H},59.66,41.9,.78,1.13,Cream,2);
            Tube(M,Nickel,.76,9,2.,{{-53.2,Y-6.,H+13.},{-50.,Y-6.,H+13.},
                {-50.,Y+6.,H+13.},{-53.2,Y+6.,H+13.}});
            for (double D:{-1.,1.})
                Pad(M,{-53.2,Y+D*25.,H-16.},3.43,2.94,.83,.63,Edge,2);
        }
    }
    FaceOut(M,Start,1.);
    M.Part({-193.,-69.,85.1},Axis::Top,0.,0.,7,{
        {0.,9.,-74.,Steel},{2.,9.74,-10.,Lining},{74.,9.74,0.,Lining},
        {78.,8.3,26.,Blue},{81.,5.4,57.,Blue},{82.,2.24,85.,Steel}});
    Shell(M,{-193.,-69.,167.},Axis::Top,4.,4.,6.,2.,Nickel);
    Tube(M,Steel,1.42,8,0.,{{-193.,-74.,171.},{-193.,-64.,171.}});
    for (double H:{112.,144.}) Shell(M,{-193.,-69.,H},Axis::Top,20.5,20.5,2.6,10.25,Edge,6);
}

inline void Front(Mesh& M,bool Transparent,bool Tour=false,bool Blank=false)
{
    // Наклон стекла и привязанные к нему щётки.
    const auto Start=M.Vertices.size();
    if (Transparent)
        Shell(M,{210.4,0.,165.},Axis::Back,150.,63.,.47,4.4,Pane,6,.12);
    else
    {
        for (double S:{-1.,1.})
        {
            Pad(M,{207.,74.4*S,165.},3.8,64.8,6.8,1.84,Gasket);
            Tube(M,Horn,.79,8,1.,{{215.,37.*S,134.},{216.,35.*S,137.},{217.,37.*S+12.,149.}});
            Tube(M,Gasket,.99,9,1.,{{217.,37.*S-14.,145.},{217.25,37.*S+12.,149.},
                {217.,37.*S+37.,153.}});
            Pad(M,{212.4,37.*S,134.},4.,4.,3.61,2.,Edge);
        }
        for (double H:{133.,196.})
            Pad(M,{205.,0.,H},151.,5.41,8.74,2.57,Gasket,4);
    }
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[0]-=.19f*(V.Position[2]-131.f);
        auto& N=V.Normal;
        const auto P=Unit({N[0],N[1],N[2]+.19*N[0]});
        N[0]=float(P.X); N[1]=float(P.Y); N[2]=float(P.Z);
    }
    if (Transparent) return;
    Shell(M,{197.,0.,85.},Axis::Back,151.,93.,17.,3.2,Cream,5,.78);
    Pad(M,{213.97,0.,114.},151.,22.,.25,1.41,Band);
    if (!Blank) Type(M,{214.28,0.,114.},U"ХАРОВСК",11.7,Letter);
    // Воздухозаборник, оптика, указатели и хромированные ободки.
    Pad(M,{213.91,0.,82.},72.,38.,1.82,6.42,Gasket,6);
    Pad(M,{215.58,0.,82.},68.,34.,.64,5.4,Trim,6);
    for (int J=-4;J<=4;++J)
    {
        const double H=82.+3.31*J,W=64.-.34*J*J;
        Pad(M,{216.14,0.,H},W,2.94,.38,1.24,Felt,2);
        Pad(M,{216.48,0.,H+1.24},W,.51,.37,.24,Steel,2);
    }
    Pad(M,{216.84,0.,82.},4.87,33.4,.57,.74,Steel);
    for (double S:{-1.,1.})
    {
        LensCap(M,{213.89,58.*S,91.},10.95,Lamp);
        LensCap(M,{213.89,58.*S,72.},5.66,Indicator);
        for (int K=-3;K<=3;++K)
        {
            const double Y=K*2.28;
            const double H=std::sqrt(8.7*8.7-Y*Y);
            Tube(M,Nickel,.105,6,0.,{{215.71-.005*Y*Y,58.*S+Y,91.-H},
                 {215.71-.005*Y*Y,58.*S+Y,91.+H}});
        }
    }
    Pad(M,{213.7,0.,56.},55.,12.4,2.32,1.31,Edge);
    for (double Side:{-1.,1.})
    {
        Wear(M,214.05,Side*38.,60.,15.,7.52,18,11+int(Side));
        for (double I:{-1.,1.}) Pad(M,{214.,66.*Side+I*3.,56.},3.43,3.43,1.6,1.715,Steel);
    }
    if (!Blank)
    {
        Pad(M,{215.93,0.,56.},53.,10.9,.44,.77,Letter);
        Type(M,{216.42,0.,56.},Tour ? U"К035ХА 35":U"В103ОС 35",5.78,Gasket);
    }
}

inline void Roofline(Mesh& M,bool Tour=false)
{
    const auto Start=M.Vertices.size();
    M.Part({},Axis::Top,75.,194.,10,{
        {198.8,20.,-90.,Cream},{199.7,20.07,-4.,Cream},{200.25,21.46,-41.,Edge},
        {201.55,21.54,22.,Edge},{202.,20.55,61.,Cream},{203.41,20.15,4.,Cream},
        {207.2,19.75,8.,Cream},{212.,18.4,19.,Cream},{215.,16.7,32.,Cream},
        {218.,13.97,47.,Roof},{220.,10.66,62.,Roof},{221.6,5.06,77.,Roof},
        {222.66,1.35,86.,Roof}});
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        if (V.Position[0]>155.f) V.Position[0]-=13.f;
    }
    for (int I=-3;I<=3;++I)
        Shell(M,{67.,20.3*I,222.57},Axis::Top,4.2,211.,2.43,2.1,Roof,6,1.05);
    Shell(M,{-104.,0.,222.42},Axis::Top,81.2,72.,1.19,6.14,Gasket,5,.58);
    Shell(M,{-104.,0.,223.5},Axis::Top,80.,71.,1.5,5.74,Cream,5,.68);
    if (!Tour) for (double S:{-1.,1.}) Beacon(M,S);
}

inline void Ends(Mesh& M)
{
    Shell(M,{-198.,0.,199.74},Axis::Face,154.,3.37,16.,1.43,Cream,4,.52);
    Shell(M,{-198.,0.,44.9},Axis::Face,154.,9.1,16.,1.42,Cream);
    for (double S:{-1.,1.})
        Shell(M,{-198.,64.6*S,54.99},Axis::Face,23.8,13.8,16.,1.33,Cream);
    const auto Start=M.Vertices.size();
    for (double S:{-1.,1.})
    {
        Pad(M,{209.,84.5*S,106.},11.2,33.4,4.55,3.4,Horn,5);
        for (int J=-1;J<=1;++J)
        {
            const double H=106.+10.*J;
            Pad(M,{213.37,84.5*S,H},9.55,9.91,1.64,1.95,J>0 ? Indicator:J<0 ? Lamp:Tail,4);
            for (double Z:{-2.,0.,2.})
                Pad(M,{214.95,84.5*S,H+Z},8.,.32,.23,.15,J ? Steel:Band,1);
        }
        for (double H:{76.,174.})
        {
            Pad(M,{212.,80.*S,H},8.5,5.,2.63,.53,Steel);
            Shell(M,{215.,76.*S,H-4.15},Axis::Top,2.93,2.93,8.3,1.465,Nickel,4);
        }
        LensCap(M,{211.7,82.*S,186.},3.54,Tail);
    }
    FaceOut(M,Start,0.);
    for (double D:{-1.,1.})
    {
        Shell(M,{206.*D,0.,32.},Axis::Top,189.,38.,16.5,12.,Horn,6,2.1);
        for (double S:{-1.,1.})
        {
            Shell(M,{211.*D,57.*S,35.},D>0 ? Axis::Back:Axis::Face,8.,8.,13.48,1.74,Edge);
            Shell(M,{224.*D,57.*S,35.},D>0 ? Axis::Back:Axis::Face,3.81,3.81,.92,1.9,Nickel,3);
            Tube(M,Steel,3.65,9,0.,{{179.*D,46.*S,37.},{209.*D,46.*S,37.}});
        }
    }
    for (double D:{-1.,1.})
    {
        const auto K=M.Vertices.size();
        for (double S:{-1.,1.})
        {
            Pad(M,{224.1,57.*S,40.4},8.31,13.2,.58,1.46,Edge);
            for (double H:{37.,43.8}) Pad(M,{224.54,57.*S,H},2.4,2.4,.46,1.2,Steel,2);
            Pad(M,{224.36,77.*S,40.4},8.8,2.9,.52,.82,D<0. ? Tail:Indicator,3);
        }
        if (D<0.) FaceOut(M,K,0.);
    }
    for (int I=-9;I<=9;++I) Stroke(M,{-218.,7.55*I,48.67},9.9,1.61,.42,Trim);
}
}

inline Mesh Body(bool Tour=false)
{
    using namespace Van;
    Mesh M;
    M.Vertices.reserve(60000);
    M.Indices.reserve(280000);
    Shell(M,{-2.,0.,30.},Axis::Top,88.,418.,19.5,4.3,Edge,3,.68);
    Shell(M,{21.,0.,48.},Axis::Top,88.,372.,12.,2.3,Floor);
    for (double S:{-1.,1.}) Shell(M,{-185.,S*60.,49.},Axis::Top,14.,51.,11.,2.1,Edge);
    for (double D:{-1.,1.})
    {
        Tube(M,Edge,5.36,14,0.,{{115.*D,-65.,37.},{115.*D,65.,37.}});
        for (double S:{-1.,1.})
        {
            Corner(M,D,S,39.,103.,Cream);
            Corner(M,D,S,103.,125.,Band);
            Corner(M,D,S,125.,200.,Cream);
        }
        Side(M,D,false,Tour);
    }
    Cabin(M);
    Compartment(M,Tour);
    Front(M,false,Tour);
    Roofline(M,Tour);
    Ends(M);
    return M;
}

inline Mesh Windshield()
{
    Mesh M;
    Van::Front(M,true);
    for (double S:{-1.,1.}) Van::Side(M,S,true);
    return M;
}

inline Mesh Door(int Side,bool Tour=false)
{
    using namespace Van;
    const double Y=38.32*Side;
    Mesh M;
    // На каждой створке своя окантовка, внутренняя обивка и тяга.
    Shell(M,{.57,-Y,129.39},Axis::Back,73.98,133.8,3.5,1.86,Cream,5,.64);
    Pad(M,{3.97,-Y,129.39},69.1,127.4,.49,2.16,Lining);
    Pad(M,{4.41,-Y,163.},60.,49.,.44,6.2,Gasket,5);
    Pad(M,{4.77,-Y,163.},57.,46.,.34,5.7,Frost,5);
    Tube(M,Steel,.89,10,1.99,{{2.75,-65.*Side,86.},{6.46,-65.*Side,86.},
        {6.46,-65.*Side,121.},{2.75,-65.*Side,121.}});
    const auto Start=M.Vertices.size();
    Wear(M,-.51,Y+8.*Side,65.8,43.,4.36,39,37+Side);
    Wear(M,-.51,8.*Side,74.,8.,4.36,15,13+Side);
    Pad(M,{-.61,Y,163.},61.6,50.24,1.32,7.4,Gasket,5);
    Pad(M,{.55,Y,163.},58.3,47.4,.59,6.46,Frost,5);
    Pad(M,{1.03,Y,180.},57.36,13.1,.32,5.72,Tint,6);
    Pad(M,{-.6,Y,114.},73.78,22.,.43,.84,Band);
    Type(M,{-.116,Y,114.},Tour ? (Side<0 ? U"БПАН":U"ЗВУК"):(Side<0 ? U"СКОРАЯ":U"ПОМОЩЬ"),10.26,Letter);
    if (Side>0)
    {
        Pad(M,{-.61,Y,82.},55.,12.4,.75,.84,Edge);
        Pad(M,{.08,Y,82.},53.,10.9,.33,.66,Letter);
        Type(M,{.45,Y,82.},Tour ? U"К035ХА 35":U"В103ОС 35",5.78,Gasket);
    }
    else
    {
        Type(M,{-.51,Y,82.},Tour ? U"35":U"103",12.33,Band);
        Pad(M,{-.59,-65.,97.},14.1,4.66,1.21,1.6,Gasket);
        Tube(M,Steel,.97,8,1.56,{{.42,-70.,97.},{3.5,-70.,97.},{3.5,-60.,97.},{.42,-60.,97.}});
        Pad(M,{-.7,-68.,90.},3.65,3.65,1.52,1.825,Nickel);
    }
    for (double H:{76.,174.})
    {
        Pad(M,{-.6,4.1*Side,H},7.9,4.71,1.46,.97,Steel);
        for (double Z:{-1.24,1.24})
            Pad(M,{.83,5.7*Side,H+Z},1.31,1.31,.45,.655,Nickel,2);
    }
    FaceOut(M,Start,0.);
    return M;
}
}
