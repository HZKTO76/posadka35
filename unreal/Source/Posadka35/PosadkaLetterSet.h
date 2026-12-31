// №42 «Мам, это я». Вымышленный двор у дома шиномонтажницы.
// См UE, пол Z=0. Подвижная калитка и стол не входят в статическую секцию.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaMothersYard::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Wash{0x978c65,.89f,0.f},Sage{0x305248,.71f,.01f},Palm{0x132c25,.66f,.01f},
    Lime{0xbcb286,.67f,.008f},Soot{0x100c09,.91f,.001f},Bark{0x341c0f,.82f,.004f},
    Sap{0x744326,.79f,0.f},Fir{0x4d3019,.73f,0.f},Weathered{0x272419,.88f,.003f},
    Cement{0x464438,.9f,.004f},Pitch{0x111313,.91f,0.f},Oxide{0x3e1f13,.81f,.18f},
    Linen{0xffbf6f,.94f,.001f},Enamel{0x061636,.26f,.36f},Zinc{0x394441,.45f,.68f};
inline Finish Tone(Finish F,double W)
{
    const auto Channel=[&](int Shift){return unsigned(std::clamp(((F.RGB>>Shift)&255u)*W,0.,255.))<<Shift;};
    return {Channel(16)|Channel(8)|Channel(0),F.Rough,F.Metal};
}
inline void Grid(Mesh& M,Mesh::Index Start,int Columns,int Row,int Col,bool Flip=false)
{
    if (!Col || !Row) return;
    const auto B=Start+Row*Columns+Col,A=B-Columns;
    if (Flip) M.Indices.insert(M.Indices.end(),{A-1,B,A,A-1,B-1,B});
    else M.Indices.insert(M.Indices.end(),{A-1,A,B,A-1,B,B-1});
}
inline void Ground(Mesh& M)
{
    // Вода с крыльца в швах двух заливок. Проходы затёрты подошвами.
    Noise G{4201};
    const auto K=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=84;++J) for (int I=0;I<=72;++I)
    {
        const double X=-220.+870.*I/72.,Y=-500.+1000.*J/84.;
        const double Trail=std::exp(-.00041*std::pow(Y-38.-42.*std::sin(X*.011),2));
        const double Pits=.21*std::sin(X*.062+Y*.031)+.18*std::cos(Y*.094-X*.021)+.4*G.Next();
        const double Damp=std::exp(-.00084*std::pow(X+93.+Pits*24.,2))*(.42+.5*Pits);
        const Finish F{0x434039,float(.93-.2*Trail-.6*Damp),.002f};
        const double DX=.07*(G.Next()-.5),DY=.08*(G.Next()-.5);
        M.Add({X,Y,0.},Unit({DX,DY,1.}),Tone(F,.73+.11*Trail+.43*Pits-.52*Damp));
        Grid(M,K,73,J,I,true);
    }
    for (double X:{-91.,183.,471.})
    {
        const Pen P{M,{X,0.,.012},true};
        for (int I=0;I<20;++I)
        {
            const double U=I*50.-500.;
            P.Line(.33,Cement,{{U,.16},{U+50.,.16}});
            P.Line(.31,Pitch,{{U,0.},{U+16.,G.Next()-.42},{U+41.,-.18},{U+50.,0.}});
            if (G.Next()<.22)
                P.Line(.1,Weathered,{{U+16.,0.},{U+18.,7.},{U+13.,16.},{U+21.,19.},{U+28.,24.}});
        }
    }
    // Шероховатый отлив и тёмная щель под отмосткой.
    Stroke(M,{215.,0.,-5.},870.,1000.,9.93,Pitch);
}

// Дом строится к −X и разворачивается к зрителю целиком.
inline void RenderCoat(Mesh& M,double Left,double Right,double Base,double Top,Noise& G)
{
    const int N=int(std::ceil((Right-Left)/10.)),H=int(std::ceil((Top-Base)/9.));
    const auto K=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=H;++J) for (int I=0;I<=N;++I)
    {
        const double Y=Left+(Right-Left)*I/N,Z=Base+(Top-Base)*J/H;
        const double Damp=.25*std::exp(-.00039*(Z-39.)*(Z-39.));
        const bool Edge=I==0 || I==N || J==0 || J==H;
        const double Wet=.23*std::exp(-.008*(std::abs(Y)-246.)*(std::abs(Y)-246.))*std::clamp((95.-Z)*.027,0.,1.);
        const double Wear=.83+.115*G.Next()+.053*std::cos(.068*Y+.018*Z)-Damp-Wet;
        const double X=Edge ? 0.:.29*G.Next();
        const double A=.1*(G.Next()-.5),B=.08*(G.Next()-.5);
        M.Add({X,Y,Z},Unit({-1.,A,B}),Tone(Wash,Wear));
        Grid(M,K,N+1,J,I);
    }
}

inline void Frame(Mesh& M,double Y)
{
    // Откос, плетёные шторы в два полотнища, подоконник с капельником.
    for (double S:{-1.,1.})
    {
        Stroke(M,{7.,Y+S*59.,165.},14.,4.,130.,Lime);
        Stroke(M,{7.,Y,165.+S*62.5},14.,114.,5.,Lime);
        const auto K=Mesh::Index(M.Vertices.size());
        for (int J=0;J<=11;++J) for (int I=0;I<=48;++I)
        {
            const double Y1=Y+S*29.+(I-24)*1.22,Z=102.+J*11.51;
            const double A=I*.83+.59*std::sin(J*.45+S);
            const double W=1.-.48*std::pow((Z-162.)/63.,2);
            const double Edge=I==0 || I==48 ? .54:1.;
            M.Add({20.+std::cos(A)*2.,Y1,Z},Unit({-1.,-1.37*std::sin(A),.041*std::sin(A)}),
                Tone(Linen,Edge*W*(.84-.18*std::cos(A)+.06*std::cos(2.*A))));
            Grid(M,K,49,J,I);
        }
        const double U=Y+S*29.;
        for (double D:{-1.,1.}) Stroke(M,{7.,U+D*26.,164.},5.,5.3,121.,Lime);
        Stroke(M,{7.,U,198.},5.,47.,5.,Lime);
        for (double Z:{135.,186.})
            Tube(M,Brass,.62,9,2.,{{4.4,U+24.*S,Z},{.14,U+24.*S,Z},{.14,U+24.*S,Z+7.},{4.4,U+24.*S,Z+7.}});
        for (int J=0;J<3;++J)
        {
            const double Y2=Y+S*(62.5+3.2*J);
            Plaque(M,{0.,Y2,164.},3.61,149.+2.*J,4.7-J*.91,.61,J==1 ? Sage:Lime,2);
        }
        for (double Z:{102.,227.})
            Disk(M,{-3.8,Y+S*65.7,Z},.54,.24,Zinc,4);
    }
    for (double Z:{99.,230.}) Plaque(M,{0.,Y,Z},147.,10.,6.,1.5,Sage);
    Plaque(M,{-6.,Y,230.},135.,4.7,1.7,1.,Lime);
    Shell(M,{0.,Y,95.},Axis::Face,153.,4.,14.,.88,Palm);
    Stroke(M,{-12.,Y,92.6},1.,151.,1.,Zinc);
    for (int I=-5;I<=5;++I)
    {
        const double U=Y+11.9*I;
        Plaque(M,{0.,U,241.},10.,11.4,5.,4.7,Lime,3);
        Disk(M,{-5.,U,241.},2.52,.62,Sage,4);
    }
    Plaque(M,{0.,Y,249.},155.,7.,8.,1.3,Palm);
    Plaque(M,{0.,Y,253.},162.,2.,11.,.52,Zinc);
}

inline void Door(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        Stroke(M,{8.,46.5*S,145.},16.,7.,206.,Fir);
        Plaque(M,{0.,S*50.,147.},13.5,211.,4.6,1.6,Sage);
        Plaque(M,{-4.6,S*54.,147.},1.2,207.,1.,.49,Lime);
        for (double Z:{61.,141.,234.}) Disk(M,{-4.7,S*48.,Z},.61,.42,Zinc,4);
    }
    Plaque(M,{0.,0.,251.},123.,13.,6.,1.,Sage);
    Stroke(M,{8.,0.,245.},16.,86.,6.,Fir);
    // Филёнки, латунная накладка и потёртая нажимная ручка.
    Stroke(M,{12.,0.,142.},6.,86.,200.,Soot);
    Shell(M,{10.,0.,142.},Axis::Face,85.4,199.3,5.5,.59,Bark);
    for (double Y:{-18.,18.}) for (int I=0;I<2;++I)
    {
        const double H=I ? 87.:68.,Z=I ? 185.:89.;
        Plaque(M,{4.5,Y,Z},29.,H,1.52,2.,Fir,4);
        Plaque(M,{2.98,Y,Z},24.,H-5.,.93,1.7,Bark);
        for (int J=-2;J<=2;++J) Stroke(M,{1.86,Y+J*4.,Z},.45,.66,H-10.,Sap);
    }
    for (double H:{67.,216.})
        Tube(M,Zinc,1.23,14,0.,{{3.,-42.9,H},{3.,-42.9,H+9.}});
    Shell(M,{4.5,35.,130.},Axis::Face,6.4,22.,1.21,1.66,Dull);
    Disk(M,{3.28,35.,124.},1.49,.68,Brass,6);
    Stroke(M,{2.57,35.,124.},.19,.31,1.55,Soot);
    Disk(M,{3.28,35.,135.},2.1,1.3,Brass,5);
    Tube(M,Gilt,1.12,13,3.5,{{2.,35.,135.},{-3.,35.,135.},{-5.,32.,135.},{-4.,22.,135.}});
    Disk(M,{4.5,0.,195.},1.54,1.03,Brass,6);
    Disk(M,{3.47,0.,195.},1.1,.23,Glass,6);
    Stroke(M,{2.,0.,48.5},6.,84.,10.,Zinc);
    // Ступени из четырёхсантиметровой доски, две тетивы под вылетом.
    for (double S:{-1.,1.})
    {
        Stroke(M,{-31.,S*65.,19.},62.,7.,38.,Weathered);
        Stroke(M,{-76.,S*65.,12.},28.,7.,24.,Bark);
        Stroke(M,{-104.,S*65.,5.},28.,7.,10.,Fir);
    }
    for (int I=0;I<7;++I)
    {
        const double X=I<3 ? -10.5-I*21.:-70.-(I-3)*14.;
        const double Z=I<3 ? 42.:I<5 ? 28.:14.;
        const double W=I<3 ? 20.76:13.78;
        Shell(M,{X,0.,Z-4.},Axis::Top,159.,W,4.,.92,I%2 ? Bark:Fir,3,.51);
        for (double S:{-1.,1.}) for (double Q:{-1.,1.})
            M.Part({X+Q*.29*W,S*65.,Z-.1},Axis::Top,0.,0.,3,{{0.,.51,-24.,Zinc},{.15,.42,61.,Nickel}});
        for (int J=-3;J<=3;++J)
        {
            const double U=J*1.62;
            Pen{M,{X,0.,Z+.029},true}.Line(.083,J%2 ? Sap:Weathered,
                {{-56.,U},{-19.,U+.2*std::cos(I+J)},{14.,U-.26},{55.,U+.16}});
        }
    }
    Plaque(M,{-32.,0.,42.},72.,42.,1.3,2.4,Rubber,4,Axis::Top);
    for (int I=-8;I<=8;++I) Stroke(M,{-32.+2.2*I,0.,43.43},1.,68.,.34,Pitch);
}

inline void PorchLight(Mesh& M)
{
    // Колпак, молочная колба, защитная сетка и ввод под навес.
    Tube(M,Wire,.67,10,5.,{{-.8,85.,204.},{-.8,85.,268.},{-.8,145.,268.},{-.8,480.,268.}});
    for (double Y:{85.,148.,247.,328.,452.})
        Plaque(M,{0.,Y,268.},1.72,5.4,1.68,.48,Zinc);
    Disk(M,{0.,85.,204.},9.,2.07,Soot,8);
    Tube(M,Zinc,1.31,14,5.7,{{-2.,85.,204.},{-9.,85.,204.},{-9.,85.,221.},{-22.,85.,221.},{-22.,85.,214.}});
    M.Part({-22.,85.,215.},Axis::Bottom,0.,0.,10,{{0.,3.41,-60.,Bakelite},{2.6,4.25,4.,Wire},
        {4.,9.8,-35.,Zinc},{4.7,9.8,35.,Zinc},{4.81,6.3,88.,Sage},{6.2,6.16,7.,Linen},
        {14.,6.,11.,Light},{17.,4.62,35.,Light},{18.2,1.98,68.,Light}});
    for (int I=0;I<8;++I)
    {
        const double A=.25*Pi*I,X=std::sin(A),Y=std::cos(A);
        Tube(M,Trim,.23,6,2.5,{{-22.+7.*X,85.+7.*Y,210.25},{-22.+7.*X,85.+7.*Y,198.},
            {-22.+3.*X,85.+3.*Y,195.4},{-22.,85.,195.4}});
    }
    for (int I=0;I<24;++I)
    {
        const double A=Pi*I/12.,B=Pi*(I+1)/12.;
        Tube(M,Trim,.26,6,0.,{{-22.+7.*std::sin(A),85.+7.*std::cos(A),201.},
            {-22.+7.*std::sin(B),85.+7.*std::cos(B),201.}});
    }
    Plaque(M,{0.,-82.,191.},36.,27.,2.,2.8,Enamel);
    Plaque(M,{-2.,-82.,191.},32.,23.,.32,1.9,Lime);
    Plaque(M,{-2.32,-82.,191.},30.6,21.6,.26,1.34,Enamel);
    Pen{M,{-2.67,-82.,191.}}.Text(U"35",14.3,Lime);
    for (double S:{-1.,1.}) Disk(M,{-2.,-82.+16.8*S,191.},.61,.47,Steel,5);
}

inline void House(Mesh& M)
{
    Noise G{8185};
    const auto A=M.Vertices.size();
    Stroke(M,{30.,0.,161.},8.,1000.,322.,Soot);
    for (double S:{-1.,1.})
    {
        RenderCoat(M,275.*S-225.,275.*S+225.,42.,100.,G);
        RenderCoat(M,370.5*S-129.5,370.5*S+129.5,100.,230.,G);
        RenderCoat(M,84.5*S-34.5,84.5*S+34.5,100.,230.,G);
        RenderCoat(M,275.*S-225.,275.*S+225.,230.,248.,G);
        Frame(M,180.*S);
        // Отлив оставляет две дорожки в извести. Простукивается сетка
        // трещин у нижнего угла рамы, дальше по стене следы тоньше.
        const Pen Crack{M,{-.041,245.*S,93.}};
        Crack.Line(.18,Weathered,{{0.,0.},{1.34,-4.4},{-.89,-11.},{2.54,-15.28},{2.,-18.}});
        if (S>0.)
            Crack.Line(.095,Cement,{{2.,-18.},{6.47,-28.2},{12.,-33.8},{10.84,-39.6}});
        else
            Crack.Line(.12,Cement,{{2.54,-15.28},{7.5,-17.1},{10.8,-16.33},{17.,-22.}});
        for (int J=0;J<18;++J)
        {
            const double R=G.Next(),U=R*7.-3.5,H=3.+G.Next()*34.;
            Crack.Line(.08+.33*G.Next(),J%3 ? Silk:Paper,{{U,-.7},{U*.94,-H*.5},{U+.18,-H}});
        }
        Stroke(M,{6.,S*275.,20.5},14.,450.,41.,Cement);
        for (int I=0;I<15;++I)
        {
            const double Y=(65.+30.*I)*S;
            for (int J=0;J<2;++J)
                Shell(M,{-1.,Y,10.5+J*20.5},Axis::Face,29.51,19.91,1.06,.85,Tone(Cement,.64+.42*G.Next()),2,.28);
        }
        Stroke(M,{-2.,S*275.,41.5},5.,450.,1.,Zinc);
    }
    RenderCoat(M,-500.,500.,248.,322.,G);
    Door(M);
    PorchLight(M);
    // Обшивка свеса, торцы стропил и оцинкованная водосточная труба.
    for (int J=-8;J<=8;++J) Stroke(M,{-24.,58.*J,295.},48.,8.,15.,Bark);
    for (int I=0;I<4;++I) Stroke(M,{-6.-12.*I,0.,304.},11.76,1000.,3.,Sap);
    for (int I=0;I<7;++I) Stroke(M,{-6.-9.*I,0.,319.-1.8*I},9.36,1000.,4.,Zinc);
    Stroke(M,{-49.,0.,300.},4.,1000.,17.,Palm);
    Stroke(M,{-25.,0.,311.},49.,1000.,10.,Bark);
    Tube(M,Zinc,4.36,21,14.,{{-52.,365.,302.},{-52.,365.,272.},{-12.,365.,246.},{-12.,365.,26.},{-46.,365.,13.}});
    for (double Z:{55.,143.,232.})
    {
        M.Part({-12.,365.,Z},Axis::Top,0.,0.,6,{{0.,4.99,-70.,Steel},{2.8,4.99,69.,Trim}});
        Stroke(M,{-4.,365.,Z+1.4},8.3,4.,2.,Zinc);
    }
    Yaw(M,A,{-220.,0.,0.},180.);
}

inline void Wheel(Mesh& M,double Z,double Phase)
{
    // Два снятых колеса без дисков. Открытый борт, плечевые канавки, швы формы.
    struct Band {double Radius,H,Angle;};
    constexpr Band Shape[]={{17.8,1.7,-170.},{19.,.55,-115.},{22.,.01,-90.},
        {23.,.17,-79.},{24.,.02,-89.},{27.5,.82,-62.},{29.45,2.,-37.},{30.,3.2,-5.},
        {30.2,5.,-4.},{29.62,5.4,0.},{30.27,5.87,0.},{30.4,8.54,0.},{29.8,8.83,0.},
        {30.4,9.16,0.},{30.29,12.75,1.},{29.53,13.04,2.},{30.21,13.4,3.},
        {30.11,15.2,9.},{29.54,16.46,26.},{27.14,17.65,55.},{24.1,18.32,86.},
        {22.7,18.48,90.},{22.6,18.32,94.},{22.25,18.48,90.},{20.1,18.,115.},
        {17.8,16.8,161.},{17.8,15.8,190.},{20.,16.,250.},{25.,15.8,253.},
        {27.45,13.8,193.},{27.71,5.,175.},{25.,2.6,104.},{21.,2.5,91.},
        {17.8,2.72,170.},{17.8,1.7,-170.}};
    const auto K=Mesh::Index(M.Vertices.size());
    int Row=0;
    for (const auto B:Shape)
    {
        for (int I=0;I<=192;++I)
        {
            const double A=I*Pi/96.+Phase,DX=std::cos(A),DY=std::sin(A);
            const double D=B.Angle*Pi/180.,R=std::cos(D);
            const auto F=Row>=26 || Row==9 || Row==12 || Row==15 ? Rubber:Pitch;
            const bool Cut=Row>=6 && Row<=18 && (I+(Row>12 ? 2:0))%4==0;
            const double Tread=B.Radius-(Cut ? .72:0.);
            M.Add({-152.+DX*Tread,-183.+DY*Tread,Z+B.H},
                  {DX*R,DY*R,std::sin(D)},Tone(F,Cut ? .36:.64+.24*std::sin(3.*A+Row*.42)+.16*(I%2)));
            Grid(M,K,193,Row,I,true);
        }
        ++Row;
    }
}

inline void Uprights(Mesh& M)
{
    Noise G{297};
    for (double Y:{28.,134.})
    {
        Shell(M,{44.,Y,0.},Axis::Top,9.,9.,143.,.48,Fir,4,.24);
        Plaque(M,{44.,Y,143.},9.,9.,1.,.3,Zinc,3,Axis::Top);
        // Облупившаяся краска на доступных сторонах, не заходя на петли.
        for (int J=0;J<2;++J)
        {
            const auto A=M.Vertices.size();
            Pen P{M,{-4.516,0.,0.}};
            for (int I=0;I<52;++I)
            {
                const double U=7.2*G.Next()-3.6,Z=1.+116.*G.Next(),H=3.+22.*G.Next();
                const double W=.034+.146*G.Next(),DY=.56*(G.Next()-.5);
                P.Line(W,I%3 ? Bark:Sap,{{U,Z},{U+DY,Z+H*.33},{U+DY*.51,Z+H*.71},{U,Z+H}});
            }
            for (double Z:{12.,132.})
            {
                Disk(M,{-4.5,0.,Z},1.34,.26,Oxide,5);
                Disk(M,{-4.76,0.,Z},.78,.41,Steel,5);
                P.Centre={-5.19,0.,Z};
                P.Line(.14,Wire,{{-.54,-.31},{.54,.31}});
            }
            Yaw(M,A,{44.,Y,0.},J*180.);
        }
    }
    for (double H:{31.,109.}) Stroke(M,{41.,319.25,H},5.,361.5,9.,Weathered);
    for (int I=0;I<32;++I)
    {
        const double H=123.+5.*G.Next(),Y=144.1+I*11.3;
        Shell(M,{43.5,Y,H*.5+5.},Axis::Back,10.93,H,2.66,.8,Tone(Sage,.48+.58*G.Next()),2,.36);
        const auto A=M.Vertices.size();
        Pen P{M,{-.016,0.,0.}};
        for (int J=0;J<9;++J)
        {
            const double V=G.Next()*9.-4.5,Z=8.+G.Next()*98.;
            P.Line(.08,J%3 ? Palm:Fir,{{V,Z},{V+.15,Z+7.},{V-.12,Z+15.},{V,Z+21.}});
        }
        for (double H1:{31.,109.}) Disk(M,{0.,0.,H1},.43,.26,Oxide,3);
        Yaw(M,A,{46.16,Y,0.},180.);
    }
}

inline void Sheds(Mesh& M)
{
    // Участок между двумя сараями. Плотные стены под покоробленной обшивкой.
    Noise G{71};
    for (int I=0;I<3;++I)
    {
        const auto A=M.Vertices.size();
        const double Width=I==2 ? 1000.:870.;
        Stroke(M,{4.,0.,144.},8.,Width,288.,Bark);
        for (int J=0;J<22;++J)
            Stroke(M,{-.79,0.,6.6+J*13.},1.56,Width,12.69,Tone(Weathered,.64+.4*G.Next()));
        for (int J=0;J<9;++J) Stroke(M,{-4.,Width*(J-4)/8.2,144.},5.,10.,288.,Tone(Fir,.63+.17*G.Next()));
        Stroke(M,{-3.,0.,287.},22.,Width,3.,Zinc);
        Stroke(M,{-12.,0.,283.},3.,Width,6.,Palm);
        Yaw(M,A,I==2 ? Point{650.,0.,0.}:Point{215.,I ? -500.:500.,0.},I==2 ? 0.:I ? -90.:90.);
    }
}
}

inline Mesh Stage()
{
    Mesh M;
    Detail::Ground(M);
    Detail::House(M);
    Detail::Wheel(M,0.,.19);
    Detail::Wheel(M,18.49,.83);
    Detail::Uprights(M);
    Detail::Sheds(M);
    return M;
}
}
