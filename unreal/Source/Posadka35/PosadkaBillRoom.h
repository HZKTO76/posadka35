// №27. Здание ФАП. См UE, ход каталки вдоль +Y. Решётка движется отдельно.
// Центры проходов ±125, чистый проём 184×232, без порога под колёсами.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaBill::Props
{
using PosadkaStory::Handset::Mesh;
namespace Clinic
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Mint{0x476f64,.46f,.018f},Dado{0x294f4b,.36f,.021f},Lime{0x999785,.9f,.003f},
    Chalk{0xb5b6a4,.87f,.002f},Putty{0x747158,.88f,.004f},Case{0x929888,.41f,.028f},
    Board{0x0c3535,.32f,.018f},Safety{0x094126,.36f,.008f},Arrow{0xf2efcf,.44f,.007f},
    TubeWhite{0xe4ffed,.24f,.001f},Dark{0x0c1216,.39f,.047f},Sky{0x152434,.19f,.02f},
    Haze{0x31495b,.27f,.015f},Ice{0x91b1b7,.21f,.042f},Stain{0x413c2b,.57f,.012f},
    Leather{0x22271e,.38f,.03f},Ochre{0x834315,.44f,.01f},Blank{0xb0aa91,.88f,.003f};

// Гарнитура указателей. Недостающие буквы чертим той же шириной штриха.
inline void Label(Mesh& M,Point At,std::u32string_view Text,double H,Finish F)
{
    for (std::size_t I=0;I<Text.size();++I)
    {
        const auto K=M.Vertices.size();
        const Pen P{M,{}};
        const auto L=[&](std::initializer_list<std::array<double,2>> A){P.Line(.126,F,A);};
        switch (Text[I])
        {
        case U'У':L({{-.346,.52},{-.01,-.094}});L({{.33,.516},{-.17,-.476},{-.32,-.49}});break;
        case U'Г':L({{-.3,-.53},{-.3,.49},{.35,.49}});break;
        case U'П':L({{-.304,-.51},{-.304,.49},{.304,.49},{.304,-.51}});break;
        case U'Й':L({{-.21,.715},{0,.641},{.21,.715}});[[fallthrough]];
        case U'И':L({{-.31,.54},{-.31,-.49},{.31,.49},{.31,-.54}});break;
        case U'Ё': P.Text(U"Е",1.,F);for (double S:{-.18,.18}) P.Line(.135,F,{{S,.635},{S,.779}});break;
        case U'Н':for (double S:{-.31,.31}) L({{S,.54},{S,-.54}});L({{-.31,0},{.31,0}});break;
        case U'Я':L({{.29,-.54},{.29,.49},{-.16,.49},{-.29,.4},{-.29,.13},{-.16,.02},{.29,.02}});
            L({{-.31,-.51},{.025,.04}});break;
        case U'Ы':L({{-.35,.54},{-.35,-.49},{-.008,-.49},{.108,-.395},{.108,-.092},{-.02,.02},{-.35,.02}});
            L({{.34,.54},{.34,-.54}});break;
        case U'З':L({{-.3,.35},{-.18,.48},{.175,.48},{.3,.35},{.3,.12},{.14,.015},{-.1,.015}});
            L({{.14,.015},{.3,-.08},{.3,-.345},{.16,-.489},{-.2,-.489},{-.31,-.34}});break;
        case U'Д':L({{-.385,-.64},{-.385,-.43},{.385,-.43},{.385,-.64}});
            L({{-.32,-.44},{-.22,-.13},{-.18,.49},{.25,.49},{.25,-.45}});break;
        case U'Ф':L({{0,.58},{0,-.58}});
            L({{0,.35},{.21,.35},{.342,.22},{.342,-.22},{.21,-.35},{-.21,-.35},{-.342,-.22},{-.342,.22},{-.21,.35},{0,.35}});break;
        default:P.Text(Text.substr(I,1),1.,F);break;
        }
        for (auto J=K;J<M.Vertices.size();++J)
        {
            auto* A=M.Vertices[J].Position;
            A[0]=float(At.X);
            A[1]=float(At.Y+H*(A[1]+.956*(double(I)-.5*(Text.size()-1))));
            A[2]=float(At.Z+H*A[2]);
        }
    }
}

inline void Floor(Mesh& M)
{
    // Квадраты ПВХ из разных партий, износ на колее, заделанные стыки.
    Noise N{73594};
    for (int I=0;I<18;++I) for (int J=0;J<39;++J)
    {
        const double X=-345.+690.*I/18.,Y=-410.+1530.*J/39.;
        const bool Border=I==1 || I==16;
        const double T=N.Next()-.5;
        const auto K=Mesh::Index(M.Vertices.size());
        for (int A:{0,1}) for (int B:{0,1})
        {
            const double X1=X+690.*A/18.,Y1=Y+1530.*B/39.;
            const double Lane=std::abs(X1)-(Y1<180. ? 0.:125.);
            const double Wear=std::exp(-std::pow((std::abs(Lane)-35.)/29.,2.));
            const int D=int((Border ? 3.:8.)*T+3.*N.Next()-9.*Wear);
            const auto Colour=unsigned(int(Border ? 0x304539:((I+J)%2 ? 0x776856:0x6c5e4c))+D*0x10101);
            M.Add({X1,Y1,0.},{0.,0.,1.},{Colour,float(.51+.06*T-.21*Wear),.015f});
        }
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+1,K+3,K+2});
    }
    for (int I=0;I<9;++I) for (int J=0;J<17;++J)
    {
        const double X=-345.+I*76.666666667,Y=-410.+90.*J;
        const auto K=Mesh::Index(M.Vertices.size());
        const Finish F=I%3==J%3 ? Chalk:Lime;
        for (int A:{0,1}) for (int B:{0,1}) M.Add({X+A*76.666666667,Y+B*90.,325.},{0.,0.,-1.},F);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+1,K+2,K+3});
    }
}

// Проёмы в несущей стене. Наличники, отбойные планки и швы в покраске
// вынесены на обе стороны от коробки. В направлении +Y надписи идут по −X.
inline void Partition(Mesh& M)
{
    // Карман подъёмной решётки в перемычке запасного выхода.
    // Отметка дна по высоте совпадает с проёмом, закрытой плиты снизу нет.
    Stroke(M,{-153.5,610.,278.5},373.,19.,93.,Lime);
    Stroke(M,{278.5,610.,278.5},123.,19.,93.,Lime);
    for (double Y:{601.75,618.25}) Stroke(M,{125.,Y,278.5},184.,2.5,93.,Lime);
    Stroke(M,{125.,610.,320.},184.,14.,10.,Trim);
    for (int I:{-1,0,1})
    {
        const double X=I*278.5,W=I ? 123.:66.;
        for (double S:{-1.,1.})
        {
            const double Y=610.+10.5*S;
            Stroke(M,{X,Y,71.5},W,1.96,143.,Mint);
            Stroke(M,{X,Y,187.5},W,1.96,89.,Lime);
            Stroke(M,{X,Y+1.1*S,143.},W,.45,2.6,Dado);
            Stroke(M,{X,Y+1.41*S,5.},W,1.3,10.,Dado);
            Stroke(M,{X,Y+1.5*S,76.},W,1.3,9.5,Grain);
        }
        Stroke(M,{X,610.,116.},W,19.,232.,Lime);
    }
    for (double X:{-125.,125.})
    {
        for (double S:{-1.,1.})
        {
            for (double D:{-1.,1.})
            {
                Stroke(M,{X+95.5*D,610.+12.4*S,116.},7.,3.2,232.,Case);
                Stroke(M,{X+92.6*D,610.+12.15*S,116.},1.2,3.65,232.,Porcelain);
            }
            Stroke(M,{X,610.+11.95*S,235.5},198.,4.1,7.,Case);
        }
        const auto Start=M.Vertices.size();
        const Finish F=X<0 ? Board:Safety;
        Plaque(M,{},178.,34.,3.85,1.82,Nickel,4);
        Plaque(M,{-3.8,0.,0.},176.5,32.55,.72,1.3,F);
        Stroke(M,{-4.505,0.,0.},.09,174.2,30.5,F);
        Label(M,{-4.59,10.,-.54},X<0 ? U"ПРИЁМНАЯ":U"ЗАПАСНЫЙ ВЫХОД",X<0 ? 14.:10.4,Arrow);
        const Pen P{M,{-4.6,-76.,0.}};
        P.Line(2.31,Arrow,{{0.,-9.},{0.,9.}});
        P.Line(2.34,Arrow,{{-7.,2.4},{0.,9.45},{7.,2.4}});
        for (double A:{-85.,85.}) for (double B:{-13.,13.}) Disk(M,{-4.48,A,B},.38,.28,Steel,2);
        Yaw(M,Start,{X,600.51,262.},90.);
    }
    const auto K=M.Vertices.size();
    Plaque(M,{},52.,53.,1.41,2.45,Case);
    Label(M,{-1.5,0.,14.},U"ФАП",9.7,Board);
    Label(M,{-1.5,0.,-7.4},U"7",21.,Board);
    Yaw(M,K,{0.,598.53,180.},90.);
}

inline void Lamp(Mesh& M,double Y,int Index)
{
    Shell(M,{0.,Y,325.},Axis::Bottom,29.,130.,5.6,1.57,Case,3,.55);
    Plaque(M,{0.,Y,319.48},27.2,128.,.85,1.03,Putty,2,Axis::Bottom);
    for (int Side:{-1,1})
    {
        const double V=Y+Side*6.15;
        Tube(M,Index==2 && Side==1 ? Putty:TubeWhite,1.77,14,0.,{{-60.,V,315.},{60.,V,315.}});
        for (double D:{-1.,1.})
        {
            Shell(M,{D*61.,V,319.},Axis::Bottom,5.41,4.8,6.75,1.2,Porcelain,2,.45);
            Tube(M,Steel,1.825,12,0.,{{D*57.9,V,315.},{D*59.3,V,315.}});
        }
        Tube(M,Trim,.55,7,0.,{{-62.,Y+Side*13.,316.},{62.,Y+Side*13.,316.}});
    }
    for (int I=-4;I<=4;++I)
        Tube(M,Steel,.23,6,1.3,{{13.75*I,Y-13.,316.},{13.75*I,Y-12.,311.},
                                      {13.75*I,Y+12.,311.},{13.75*I,Y+13.,316.}});
}

// Полосы краски и поручни. Наружные границы — x=±345, y=−410 и 1120.
inline void BayWall(Mesh& M,double L,double R,bool Aperture=false)
{
    const double W=R-L,Y=(L+R)*.5;
    Stroke(M,{2.5,Y,71.5},5.,W,143.,Mint);
    Stroke(M,{2.5,Y,234.},5.,W,182.,Lime);
    Stroke(M,{-.41,Y,5.5},1.63,W,11.,Dado);
    Stroke(M,{-.31,Y,143.},.94,W,2.73,Dado);
    Stroke(M,{-1.21,Y,321.},3.1,W,6.4,Chalk);
    if (Aperture) return;
    Tube(M,Dado,2.12,12,4.,{{0.,L+9.,88.},{-6.5,L+9.,88.},{-6.5,R-9.,88.},{0.,R-9.,88.}});
    for (double T=L+35.;T<R-11.;T+=106.)
        Stroke(M,{-2.95,T,87.3},6.37,5.65,4.,Trim);
    Noise N{unsigned(W*7.)};
    for (int I=0;I<29;++I)
    {
        const double A=L+23.+(W-46.)*N.Next(),B=45.+65.*N.Next(),D=.61+14.*N.Next();
        Pen{M,{-.093,A,B}}.Line(.078+.132*N.Next(),I%3 ? Dado:Putty,{{-.44*D,-.31},{0.,-.16},{.56*D,.41}});
    }
}

inline void Window(Mesh& M)
{
    Stroke(M,{342.5,205.,46.},5.,250.,92.,Mint);
    Stroke(M,{342.5,205.,293.5},5.,250.,63.,Lime);
    Stroke(M,{339.,205.,177.},5.,250.,170.,Dark);
    Stroke(M,{334.,205.,91.},20.,271.,4.,Case);
    for (double Y:{83.,327.}) Stroke(M,{335.,Y,177.},11.,6.,170.,Chalk);
    for (double Z:{94.,225.,259.}) Stroke(M,{334.,205.,Z},9.,240.,6.,Case);
    for (double Y:{145.,265.}) Stroke(M,{332.,Y,241.},5.,112.,26.,Haze);
    for (double Y:{143.5,264.5})
    {
        Stroke(M,{334.,Y,159.5},3.67,115.,125.,Sky);
        for (int I=0;I<6;++I)
        {
            const double EY=Y-45.+I*18.11,H=12.+std::cos(13.75*I+.04*Y)*7.21;
            Stroke(M,{332.1,EY,97.+.5*H},.27,18.11,H,Dark);
            Stroke(M,{332.1,EY+4.,96.5+H},.27,3.51,6.1,Dark);
            for (int J=-1;J<2;++J) if (I!=1 && (I-J)%3!=1)
                Stroke(M,{331.87,EY+4.41*J,94.6+H},.32,1.95,2.23,(I+J)%4 ? Haze:Light);
        }
        Stroke(M,{331.79,Y,132.},.57,111.,4.8,Putty);
        Stroke(M,{331.71,Y,136.},.49,111.,1.24,Case);
    }
    // Выбитый участок переплёта и сердцевина расколотого дерева.
    for (double S:{-1.,1.})
    {
        const double D=S<0 ? 77.:79.;
        Stroke(M,{334.5,204.,178.+S*(4.+D*.5)},7.,9.,D,Chalk);
        Stroke(M,{334.3,204.,178.+S*2.61},6.1,9.,3.56,Ochre);
        for (int I=0;I<8;++I)
        {
            const double A=1.+.4*((I*5+int(S)+3)%8);
            Stroke(M,{333.6,200.1+1.11*I,178.+S*(4.-.5*A)},5.29,1.11,A,I%3 ? Case:Scratch);
        }
    }
    Disk(M,{331.21,203.,178.},1.38,.14,Ebony,6);
    Noise N{71235};
    for (double S:{-1.,1.})
    {
        // Трещины в стёклах от крепежа разрушенной стойки.
        for (int I=-3;I<=3;++I)
        {
            const double Y=204.+S*4.5,Z=178.+I*.48;
            const double B=4.+N.Next()*(I%2==0 ? 26.:38.),H=I*10.3+N.Next()*7.-4.;
            const double T=N.Next()*4.1-2.,J=N.Next()*4.-1.;
            const Pen P{M,{332.06,Y,Z}};
            P.Line(.113+N.Next()*.19,Ice,{{0.,0.},{S*B*.21,.29*H+T},{S*B*.45,.46*H+T},
                {S*B*.53,.56*H+J},{S*B*.94,.8*H},{S*B,H}});
            P.Line(.101,Haze,{{S*B*.45,.46*H+T},{S*B*.48,.32*H+3.63},{S*B*.63,.55*H+3.87}});
            if (I%2) P.Line(.26,Ice,{{S*B*.21,.29*H+T},{S*B*.24,.45*H+T},{S*B*.31,.61*H+T}});
        }
        // Шторы собраны на концах штанги, одна сорвана с крючка.
        const double Y=S<0 ? 94.:309.;
        for (int I=0;I<7;++I)
        {
            const double A=Y+I*3.15,D=2.17*std::sin(I*1.72),B=(S<0 ? 0.:I*4.11);
            const auto K=Mesh::Index(M.Vertices.size());
            for (int J=0;J<2;++J)
            {
                const double V=D+J*(2.17*std::sin((I+1)*1.72)-D);
                M.Add({317.+V,A+J*3.15,268.-B-(S>0 ? 4.11*J:0.)},{-1.,0.,0.},Sheet);
                M.Add({316.+V*1.41,A+J*3.15,113.+std::cos(I+J)*1.74-B-(S>0 ? 4.11*J:0.)},
                      {-1.,0.,0.},Seam);
            }
            M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+1,K+3,K+2});
        }
    }
    Tube(M,Steel,1.18,10,2.,{{340.,68.,268.},{317.,68.,268.},{317.,341.,268.},{340.,341.,268.}});
    // Выщербленный подоконник и осколки вне траектории носилок.
    for (int I=0;I<34;++I)
    {
        const double X=I<12 ? 325.31+N.Next()*4.6:253.+N.Next()*59.;
        const double Y=207.+N.Next()*108.-47.;
        const double Z=I<12 ? 93.04:.04;
        const auto K=Mesh::Index(M.Vertices.size());
        const double D=.81+N.Next()*3.02;
        M.Add({X-.41,Y,Z},{0.,0.,1.},Haze);
        M.Add({X-.32,Y+D,Z+.14},{0.,0.,1.},Ice);
        M.Add({X+.89,Y+.49,Z+.01},{0.,0.,1.},Sky);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2});
    }
    // Чугунный радиатор. Вентили и подача на стояк.
    for (int I=-7;I<=7;++I)
        Plaque(M,{337.,204.+9.1*I,49.},8.2,58.,12.6,3.2,Case,3);
    for (double Z:{25.,73.})
        Tube(M,Putty,2.98,9,0.,{{330.,130.,Z},{330.,324.,Z}});
    Tube(M,Case,2.58,9,0.,{{330.,324.,0.},{330.,324.,92.}});
    Disk(M,{329.,308.,73.},4.42,6.72,Vermilion,5);
    Disk(M,{322.73,308.,73.},1.22,.98,Steel,3);
}

inline void Chair(Mesh& M,Point At,double Heading,bool Down)
{
    const auto Start=M.Vertices.size();
    for (double V:{-20.,20.})
    {
        Tube(M,Steel,1.36,9,3.6,{{-20.,V,1.6},{-18.,V,40.},{15.,V,40.},{20.,V,1.6}});
        Tube(M,Trim,1.22,9,3.2,{{9.,V,39.},{19.,V,49.},{25.,V,80.}});
        for (double X:{-20.,20.})
            Plaque(M,{X,V,0.},3.52,3.52,3.45,1.76,Rubber,3,Axis::Top);
    }
    Tube(M,Nickel,1.09,8,0.,{{-18.,-20.,34.},{-18.,20.,34.}});
    Shell(M,{0.,0.,41.1},Axis::Top,46.,44.,4.8,3.65,Leather,3,1.);
    Plaque(M,{0.,0.,45.87},45.,43.,.8,3.2,Leather,3,Axis::Top);
    Shell(M,{24.,0.,69.},Axis::Face,45.8,23.,4.96,3.34,Leather,3,1.);
    for (double V:{-18.,18.})
        Disk(M,{19.16,V,69.},.77,.45,Steel,3);
    if (Down) for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const auto Z=P[2];P[2]=-P[1];P[1]=Z;
        }
        V.Position[2]+=23.f;
    }
    Yaw(M,Start,At,Heading);
}

inline void Form(Mesh& M,Point At,double YawDeg)
{
    const auto Start=M.Vertices.size();
    Stroke(M,{0.,0.,.053},29.7,21.,.096,Blank);
    const Pen P{M,{0.,0.,.136},true};
    P.Line(.22,Board,{{-9.,13.},{9.,13.},{9.,9.},{-9.,9.},{-9.,13.}});
    for (int I=0;I<8;++I) P.Line(.068,Stain,{{-9.,7.-I*2.4},{9.,7.-I*2.4}});
    P.Text(U"035",1.71,Board);
    Yaw(M,Start,At,YawDeg);
}

inline void Registration(Mesh& M)
{
    const auto K=M.Vertices.size();
    // Смотровая стойка. Часть карточек вытащена, ящик оставили открытым.
    Stroke(M,{-21.,0.,52.},41.,198.,104.,Grain);
    for (int I=-2;I<=2;++I) for (int J=0;J<3;++J)
    {
        const double Z=21.+J*32.,Y=I*39.1;
        const double D=I==1 && J==2 ? 25.:0.;
        Plaque(M,{-41.-D,Y,Z},38.6,31.5,2.7,.93,Ash);
        Tube(M,Nickel,.62,7,1.,{{-43.55-D,Y-6.,Z+8.},{-47.-D,Y-6.,Z+8.},
                                {-47.-D,Y+6.,Z+8.},{-43.55-D,Y+6.,Z+8.}});
        if (D)
        {
            for (double S:{-1.,1.}) Stroke(M,{-55.,Y+S*17.,Z},28.,1.,25.,Ash);
            for (int N=0;N<8;++N)
                Stroke(M,{-45.-N*2.74,Y,Z+3.},2.5,31.,26.+std::cos(3.3*N),N%3 ? Paper:Putty);
        }
    }
    Shell(M,{-33.,0.,104.},Axis::Top,212.,65.,4.7,3.4,Scratch,3,.74);
    for (double V:{-92.,92.}) Stroke(M,{-29.,V,168.},40.,7.,119.,Ash);
    Stroke(M,{-8.7,0.,168.},4.,181.,119.,Dark);
    for (double Z:{148.,184.,224.})
    {
        Stroke(M,{-21.,0.,Z},24.,182.,2.3,Ash);
        for (int I=-15;I<=15;++I)
        {
            const double H=26.+2.*std::cos(9.*I+Z);
            if (Z<220. && !(I>=2 && I<6 && Z<155.))
            {
                Stroke(M,{-22.,I*5.42,Z+H*.5+1.16},18.,5.,H,I%3 ? Putty:Mint);
                Stroke(M,{-31.14,I*5.42,Z+18.},.32,3.51,9.,Blank);
            }
        }
    }
    Plaque(M,{-35.,0.,239.},154.,26.,2.41,1.74,Board);
    Label(M,{-37.49,0.,239.},U"РЕГИСТРАТУРА",9.47,Arrow);
    Form(M,{-43.,52.,108.7},-19.);
    Form(M,{-44.,46.,108.98},17.);
    // Проводной телефон, трубка сбита с базы.
    Shell(M,{-47.,-58.,108.7},Axis::Top,26.,23.,5.7,3.52,Bakelite,3,.63);
    for (int I=0;I<3;++I) for (int J=0;J<4;++J)
        Plaque(M,{-40.-J*3.86,-63.+5.*I,114.35},4.42,3.1,.93,.46,Case,2,Axis::Top);
    Tube(M,Wire,.45,6,4.,{{-44.,-70.,111.},{-56.,-83.,109.2},{-61.,-24.,109.2},{-45.,-32.,110.}});
    for (double V:{-33.,-11.})
        Shell(M,{-45.,V,108.7},Axis::Top,7.4,8.4,6.2,3.15,Dark,3,.77);
    Tube(M,Dark,2.34,12,0.,{{-45.,-33.,113.8},{-45.,-11.,113.8}});
    Yaw(M,K,{-329.,336.,0.},180.);
}

inline void Dispensary(Mesh& M)
{
    const auto K=M.Vertices.size();
    Stroke(M,{0.,0.,107.},2.57,136.,191.,Case);
    for (double V:{-66.,66.})
    {
        Stroke(M,{-21.,V,101.5},41.,2.5,202.,Case);
        for (double X:{-39.,-4.}) Stroke(M,{X,V,4.5},4.2,4.,9.,Trim);
    }
    for (int I=0;I<6;++I)
        Stroke(M,{-21.,0.,11.+I*38.},42.,136.,2.43,Case);
    for (double V:{-31.8,31.8})
    {
        Plaque(M,{-42.,V,49.},63.,73.,1.7,1.43,Case);
        Disk(M,{-43.48,V*.25,66.},1.51,2.91,Steel,3);
    }
    Noise A{223};
    for (int I=0;I<3;++I)
    {
        const double Z=88.22+I*38.;
        for (int J=-5;J<=5;++J)
        {
            const double Y=J*11.04;
            if (J==-2 || (I==2 && J>=2)) continue;
            const double H=9.+13.*A.Next();
            if ((I+J)%3==0)
            {
                M.Part({-29.,Y,Z},Axis::Top,0.,0.,4,{{0.,3.6,-82.,Grain},{H*.19,3.7,1.,Grain},
                    {H*.61,3.71,1.,Case},{H*.79,3.69,2.,Grain},{H*.86,2.14,64.,Grain},{H*.87,2.14,0.,Case},
                    {H*.88,2.29,0.,Case},{H,2.31,8.,Case}});
            }
            else
            {
                Stroke(M,{-28.,Y,Z+H*.5},16.,8.2,H,Blank);
                Stroke(M,{-36.13,Y,Z+.64*H},.29,8.2,3.58,J%2 ? Board:Vermilion);
                Stroke(M,{-36.16,Y,Z+.36*H},.36,6.,.63,Putty);
            }
        }
    }
    Yaw(M,K,{336.,909.,0.},0.);
}

inline void Boards(Mesh& M)
{
    // Пожарный пост и выцветшая схема на противоположной стене.
    const auto K=M.Vertices.size();
    Plaque(M,{0.,0.,187.},154.,89.,3.1,2.9,Board);
    Label(M,{-3.24,0.,218.},U"ПЛАН ФАП 7",9.7,Arrow);
    for (double V:{-48.,0.,48.})
    {
        Plaque(M,{-3.06,V,177.},41.,58.,.82,.7,Blank,2);
        const Pen P{M,{-3.984,V,177.}};
        P.Line(.56,Board,{{-15.,11.},{-15.,23.},{15.,23.},{15.,11.},{-15.,11.}});
        P.Line(.35,Board,{{-5.,23.},{-5.,13.}});
        P.Line(.65,Vermilion,{{-12.,13.},{-8.,13.},{-8.,12.1},{12.,12.1},{12.,18.}});
        for (int I=0;I<8;++I) P.Line(.61,Putty,{{-15.,6.-I*4.1},{15.-std::abs(I%3+V*.084),6.-I*4.1}});
        Disk(M,{-3.91,V,204.},.73,.39,Ochre,2);
    }
    M.Part({-15.,106.,0.},Axis::Top,0.,0.,5,{
        {0.,8.6,-69.,Dark},{2.,8.98,0.,Dark},{4.,8.86,4.,Vermilion},{48.,8.88,3.,Vermilion},
        {52.,8.,32.,Vermilion},{54.,5.4,71.,Vermilion},{55.,2.7,87.,Vermilion},
        {56.,2.69,0.,Brass},{61.,2.68,0.,Brass}});
    Tube(M,Dark,1.02,8,5.,{{-15.,106.,59.},{-15.,87.,56.},{-15.,89.,41.},{-15.,95.,15.}});
    Tube(M,Dark,.88,8,1.,{{-15.,105.,60.},{-15.,110.,63.},{-15.,122.,63.}});
    Stroke(M,{-23.95,106.,30.},.39,8.,16.,Blank);
    Disk(M,{-15.,106.,59.},2.97,4.8,Steel,4);
    Disk(M,{-19.7,106.,59.},2.38,.35,Arrow,4);
    Plaque(M,{0.,106.,165.},24.,32.,1.18,.98,Vermilion);
    Label(M,{-1.27,106.,165.},U"01",8.22,Arrow);
    Yaw(M,K,{-340.,50.,0.},180.);
}

inline void Rear(Mesh& M)
{
    // Часы над внутренним входом, настенная схема ФАП.
    const auto K=M.Vertices.size();
    Disk(M,{0.,0.,246.},22.,4.9,Board,10);
    Disk(M,{-4.8,0.,246.},20.,.49,Arrow,10);
    const Pen Dial{M,{-5.45,0.,246.}};
    for (int I=0;I<60;++I)
    {
        const double A=2.*Pi*I/60.,U=std::cos(A),V=std::sin(A),L=I%5 ? 17.3:14.7;
        Dial.Line(I%5 ? .32:1.3,Dark,{{19.*U,19.*V},{L*U,L*V}});
    }
    Dial.Line(1.,Ink,{{0.,0.},{14.,5.}});
    Dial.Line(1.46,Ink,{{0.,0.},{5.,-8.}});
    Disk(M,{-5.27,0.,246.},1.35,.67,Vermilion,3);
    for (double Y:{-46.,46.})
    {
        Plaque(M,{0.,Y,108.},91.8,216.,2.4,2.2,Case);
        Plaque(M,{-2.33,Y,148.},73.,104.,1.16,2.16,Board);
        for (int I=0;I<9;++I) Stroke(M,{-3.62,Y,101.+I*11.6},.36,72.,.57,Putty);
        Tube(M,Steel,1.37,9,4.,{{-2.2,Y*.28,86.},{-9.,Y*.28,86.},{-9.,Y*.28,115.},{-2.2,Y*.28,115.}});
    }
    Yaw(M,K,{0.,1115.,0.},90.);
}
}
inline Mesh Room()
{
    using namespace Clinic;
    Mesh M;
    Floor(M);
    for (int Side:{-1,1})
    {
        const auto K=M.Vertices.size();
        if (Side>0)
        {
            BayWall(M,-405.,80.);
            BayWall(M,330.,1115.);
        }
        else BayWall(M,-1115.,405.);
        Yaw(M,K,{340.*Side,0.,0.},Side<0 ? 180.:0.);
        const auto End=M.Vertices.size();
        BayWall(M,-345.,345.,true);
        Yaw(M,End,{0.,Side<0 ? -405.:1115.,0.},Side<0 ? -90.:90.);
    }
    Window(M);
    Partition(M);
    Lamp(M,-230.,0);Lamp(M,107.,1);Lamp(M,445.,2);Lamp(M,867.,3);
    Registration(M);
    Dispensary(M);
    Rear(M);
    Boards(M);
    for (double Y:{-307.,-244.,-181.,-118.}) Chair(M,{-300.,Y,0.},180.,false);
    for (double Y:{-221.,-158.,-95.}) Chair(M,{300.,Y,0.},0.,false);
    for (double Y:{763.,828.,893.}) Chair(M,{-300.,Y,0.},180.,false);
    Chair(M,{287.,382.,0.},-11.,true);
    Form(M,{271.,444.,0.},27.);
    Form(M,{267.,473.,0.},-7.);
    Form(M,{-268.,148.,0.},-32.);
    Form(M,{-295.,168.,0.},11.);
    return M;
}
}
