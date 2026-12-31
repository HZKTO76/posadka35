// №48 «Сорванный куплет». Летняя эстрада Харовска, см UE.
// Лицом к +X, по центру пятачка X=0. Стойки, пятак и стропа ставятся без сдвига.
#pragma once
#include "PosadkaDuetSet.h"
#include "PosadkaSoundcheckVan.h"
#include "PosadkaSpareSet.h"

namespace PosadkaOpenAir::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Spruce{0x79401e,.59f,.01f},Wash{0x215358,.69f,.024f},Sea{0x072734,.81f,.003f},
    Sail{0xe4ca8a,.67f,.01f},Sun{0xf79c25,.33f,.03f},Poppy{0xdb2214,.52f,.016f},
    Cable{0x050509,.52f,.003f},Frost{0xbcecff,.22f,.01f},Webbing{0xda4006,.87f,.003f};

inline void Deck(Mesh& M)
{
    // Стыки вразбежку. Под стойками и на спуске к зрителям доски заполированы.
    Stroke(M,{-40.,0.,-42.15},420.,840.,84.,Grain);
    Noise G{481};
    for (int I=0;I<56;++I)
    {
        const double Y=15.*(I-28),K=.65+.39*G.Next(),Joint=7+I*11%17;
        Drapery(M,6,30,[=](double U,double V){return Point{-250.+420.*V,Y+15.*U,0.};},
            [&](double U,double V)
            {
                const double Traffic=std::exp(-.000021*Y*Y-4.*(V-.76)*(V-.76));
                const double Fibre=.86+.15*G.Next()+.12*std::sin(17.*U+4.*V);
                auto F=Spruce; F.Rough=float(.63-.32*Traffic+.04*G.Next());
                return Shade(F,K*Fibre*(U==0. || U==1. ? .37:1.)*(std::abs(V*30.-Joint)<.1 ? .61:1.));
            });
        const double X=Joint*14.-250.;
        Stroke(M,{X,Y+7.5,-.058},.18,14.61,.14,Grain);
        for (double S:{-1.,1.})
            Stroke(M,{X+2.*S,Y+7.5+3.9*S,-.06},.55,.55,.133,Dull);
        Stroke(M,{171.,Y+7.5,-42.2},3.,14.68,81.,Shade(Wash,K));
    }
    for (double Z:{-79.,-4.}) Stroke(M,{173.,0.,Z},3.1,841.,7.,Ash);
    for (int I=1;I<=4;++I)
    {
        const double H=84.-16.8*I;
        Stroke(M,{159.9+31.*I,0.,-84.+.5*H},31.,235.,H,Elm);
        Stroke(M,{161.4+31.*I,0.,-85.6+H},33.8,236.,3.36,Spruce);
        Stroke(M,{177.3+31.*I,0.,-84.3+H},1.71,233.,1.12,Dull);
    }
}

inline Point Arc(double X,double Angle,double Offset)
{
    return {X,(410.+Offset)*std::sin(Angle),178.+(228.+Offset)*std::cos(Angle)};
}

inline void Canopy(Mesh& M)
{
    // Дуги на ребро, медная окантовка, подшитая изнутри кривая крыша.
    Noise G{482};
    for (int I=0;I<56;++I)
    {
        const double K=.69+.31*G.Next();
        Drapery(M,8,4,[=](double U,double V){return Arc(-249.+438.*U,Pi*((I+V)/56.-.5),0.);},
            [&](double U,double V){return Shade(Spruce,K*(V==0. || V==1. ? .41:.94+.12*std::cos(3.*U+15.*V)));});
    }
    Drapery(M,1,112,[](double U,double V){return Arc(189.-438.*U,Pi*(V-.5),4.);},
        [](double,double){return Wash;});
    for (double X:{-231.,-82.,63.,180.})
    {
        for (double S:{-1.,1.})
        {
            Drapery(M,2,104,[=](double U,double V){return Arc(X+8.*S,S*Pi*(V-.5),-15.+19.*U);},
                [](double U,double){return U>.85 ? Brass:Wash;});
            Stroke(M,{X,404.*S,89.},16.,16.,178.,Wash);
            for (double Z:{11.,168.}) Stroke(M,{X,404.*S,Z},17.,17.,12.,Brass);
        }
        Drapery(M,2,104,[=](double U,double V){return Arc(X-8.+16.*U,Pi*(V-.5),-15.);},
            [](double U,double){return U==.5 ? Jade:Sea;});
    }
    // Спинка ракушки. Отдельные планки разного тона с тёмными пазами.
    for (int I=-24;I<=24;++I)
    {
        const double Tint=.7+.29*G.Next();
        Drapery(M,12,6,[=](double U,double V)
        {
            const double Y=(I-.5+V)*16.4;
            return Point{-237.+1.1*std::sin(Pi*V),Y,U*(181.+228.*std::sqrt(1.-Y*Y/(410.*410.)))};
        },[&](double U,double V)
        {
            return Shade(Spruce,Tint*(.8+.19*U+.13*G.Next()+.11*std::sin(3.2*U+21.*V))*(V==0. || V==1. ? .35:1.));
        });
    }
    for (double Z:{12.,93.,170.}) Stroke(M,{-232.,0.,Z},8.4,811.,11.,Elm);
}

inline void Backdrop(Mesh& M)
{
    // Подвесной щит на талрепах, рельефный шрифт с тёплой падающей тенью.
    const auto A=M.Vertices.size();
    for (double S:{-1.,1.})
    {
        Tube(M,Steel,1.3,8,0.,{{220.,137.*S,183.},{220.,137.*S,394.}});
        Tube(M,Nickel,2.3,8,0.,{{220.,137.*S,318.},{220.,137.*S,341.}});
        Tube(M,Steel,1.4,8,0.,{{220.,137.*S,180.},{230.,137.*S,169.}});
    }
    Shell(M,{224.,0.,251.},Axis::Face,309.,119.,11.,13.,Sea,5,.81);
    Plaque(M,{213.1,0.,251.},302.,112.,1.5,9.2,Sail);
    Plaque(M,{211.7,0.,251.},298.,108.,1.57,7.5,Sea);
    for (int J=0;J<2;++J)
    {
        const auto X=210.-J*.85;
        Print(M,{X,-27.,268.+J*1.81},U"БПА",54.,J ? Sail:Wash,false);
        Print(M,{X,77.4,268.+J*1.81},U"Н",54.,J ? Poppy:Wash,false);
        Print(M,{X,0.,220.+J*.98},U"ХАРОВСК",27.,J ? Light:Wash,false);
    }
    for (double S:{-1.,1.})
    {
        Pen{M,{209.1,133.*S,220.}}.Star(9.,Poppy);
        for (int I=0;I<3;++I)
            Stroke(M,{209.85,(126.+2.*I)*S,266.-7.*I},.87,29.-4.*I,3.6,I ? Poppy:Sun);
        for (double Z:{203.,299.}) Disk(M,{210.35,S*141.,Z},1.19,1.12,Nickel,3);
    }
    Yaw(M,A,{},180.);
    // Фестоны с заломами, выцветший верх и тяжёлая прошитая кромка.
    for (double S:{-1.,1.})
    {
        Tube(M,Brass,2.,9,0.,{{-199.,S*157.,309.},{-199.,S*322.,309.}});
        for (int I=0;I<10;++I)
            Tube(M,Brass,.76,7,0.,{{-199.,S*(170.+16.*I),310.},{-193.,S*(170.+16.*I),301.}});
        Drapery(M,84,18,[=](double U,double V)
        {
            const double P=Pi*18.*U+V*V*1.17;
            return Point{-193.+7.*std::sin(P)*(1.+.44*V),
                S*(160.+161.*(S>0. ? U:1.-U)+18.*std::sin(Pi*V)),304.-V*(293.-6.*std::cos(P))};
        },[](double U,double V)
        {
            const double P=18.*Pi*U+V*V*1.17;
            return Shade(V<.04 || V>.93 ? Sail:Wash,(1.-.28*V)*(.94+.22*std::sin(P)+.14*std::sin(P*2.)));
        });
    }
}

// Длина микрофона и расположение переключателя точно как в фургоне №47.
// Применяем один жёсткий поворот и к нормалям, и к самой сетке.
inline void Align(Mesh& M,std::size_t Begin,Point Origin,Point At,Point Aim)
{
    const auto X=Unit(Aim),Y=Unit(Cross({0.,0.,1.},X)),Z=Cross(X,Y);
    const auto Rotate=[&](Point P){return Plus(Scale(X,P.X),Plus(Scale(Y,P.Y),Scale(Z,P.Z)));};
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto P=Plus(At,Rotate(Minus({V.Position[0],V.Position[1],V.Position[2]},Origin)));
        const auto N=Rotate({V.Normal[0],V.Normal[1],V.Normal[2]});
        V.Position[0]=float(P.X); V.Position[1]=float(P.Y); V.Position[2]=float(P.Z);
        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
    }
}

inline void Spot(Mesh& M,Point Lens,Point Target,double Height,Finish Glow)
{
    const auto A=M.Vertices.size();
    M.Part({},Axis::Back,0.,0.,5,{{-31.,8.,-76.,Wire},{-27.,11.,-42.,Trim},
        {-8.,11.,0.,Cable},{-6.,12.,-32.,Panel},{-1.,12.,0.,Trim},{0.,11.,88.,Steel},
        {0.,10.,90.,Wire},{-1.,9.,112.,Wire},{-.8,8.,71.,Glow}});
    for (int I=0;I<5;++I)
        M.Part({},Axis::Back,0.,0.,4,{{-25.+2.4*I,11.4,-45.,Wire},{-24.+2.4*I,11.5,45.,Wire}});
    for (double S:{-1.,1.})
    {
        Stroke(M,{3.,S*11.7,0.},10.,.51,15.,Wire);
        Stroke(M,{2.,0.,S*11.7},8.,14.,.47,Wire);
    }
    const auto Aim=Unit(Minus(Target,Lens));
    Align(M,A,{},Lens,Aim);
    const auto Pivot=Minus(Lens,Scale(Aim,17.)),H=Plus(Pivot,{0.,0.,Height-Pivot.Z});
    Tube(M,Trim,1.6,8,0.,{Pivot,H});
    Tube(M,Steel,2.8,8,0.,{Minus(H,{0.,0.,5.}),Plus(H,{0.,0.,2.})});
    Tube(M,Cable,.74,7,8.,{Minus(Lens,Scale(Aim,29.)),Minus(Lens,Scale(Aim,43.)),Plus(H,{0.,0.,.63})});
}

inline void Lighting(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double X=S>0. ? 145.:-145.,Z=S>0. ? 348.:334.;
        Tube(M,Steel,2.83,10,0.,{{X,-301.,Z},{X,301.,Z}});
        for (double T:{-1.,1.})
        {
            Tube(M,Steel,2.2,8,0.,{{X,T*296.,Z},{X,T*296.,357.}});
            if (S>0.) Spot(M,{X,125.*T,300.},{0.,66.*T,146.},Z,T<0. ? Light:Frost);
            else Spot(M,{X,160.*T,245.},{0.,66.*T,154.},Z,Sun);
        }
        // Струнная гирлянда, провис в середине пролёта.
        const auto Socket=[=](int I){return Point{X+7.,I*28.,Z-27.+.24*I*I};};
        for (int I=-10;I<=10;++I)
        {
            const auto P=Socket(I);
            if (I<10) Tube(M,Cable,.48,6,0.,{P,Socket(I+1)});
            const auto F=(I+9)%6==0 ? Sun:Light;
            M.Part(P,Axis::Bottom,0.,0.,3,{{0.,1.,-54.,Cable},{3.,1.8,0.,Brass},{5.,1.7,0.,Trim},
                {7.,3.1,-42.,F},{8.8,3.3,2.,F},{10.6,2.5,36.,F},{11.6,1.,73.,F}});
        }
        for (int I:{-10,10}) Tube(M,Cable,.53,6,0.,{Socket(I),{X,I*28.,Z}});
    }
    Tube(M,Steel,2.83,9,0.,{{-145.,0.,334.},{-84.,0.,334.}});
    Spot(M,{-120.,0.,300.},{-210.,0.,249.},334.,Light);
    for (double S:{-1.,1.})
    {
        const auto Y=163.*S;
        Shell(M,{127.,Y,0.},Axis::Top,37.,21.,11.,2.1,Panel,3,.41);
        for (int I=-2;I<=2;++I)
            M.Part({127.,Y+6.7*I,10.9},Axis::Top,0.,0.,3,{{0.,3.1,0.,Wire},{1.,3.1,0.,Steel},
                {1.35,2.7,45.,Trim},{1.6,2.34,77.,S>0. ? Frost:Sun}});
        Tube(M,Cable,.63,7,15.,{{127.,Y,.71},{129.,S*229.,.71},{61.,S*276.,.71}});
    }
}

inline void Laptop(Mesh& M)
{
    // Остановившийся проект Царёва. Две дорожки без нот, общий красный курсор.
    const auto Base=M.Vertices.size();
    Shell(M,{},Axis::Top,34.8,23.4,1.63,1.12,Steel,3,.24);
    Shell(M,{-2.65,0.,1.58},Axis::Top,32.,13.62,.18,.63,Cable);
    Shell(M,{7.53,0.,1.61},Axis::Top,11.7,6.37,.1,.52,Trim);
    for (int Row=0;Row<6;++Row)
        for (int Key=0;Key<15;++Key)
        {
            if (Row==5 && Key>4 && Key<=10) continue;
            const bool Space=Row==5 && Key==4;
            Stroke(M,{-8.+2.13*Row,2.05*(Key-7)+(Space ? 6.15:0.),1.82},1.87,Space ? 14.:1.79,.19,Panel);
        }
    Tube(M,Trim,.68,8,0.,{{-10.47,-15.72,1.58},{-10.47,15.72,1.58}});
    const auto Start=M.Vertices.size();
    Shell(M,{-.7,0.,10.47},Axis::Back,34.8,21.7,1.12,1.1,Panel,3,.23);
    Stroke(M,{.45,0.,10.39},.13,32.8,18.4,Sea);
    for (int I=0;I<2;++I)
    {
        const double Z=6.72+I*7.12;
        for (int J=0;J<52;++J)
        {
            const double Peak=.58+4.75*std::abs(std::sin(.335*J-1.7*I)*std::cos(.761*J+I));
            Stroke(M,{.54,14.93-.583*J,Z},.12,.46,Peak,I ? Wash:Brass);
        }
    }
    Stroke(M,{.62,-6.23,10.22},.1,.23,16.72,Poppy);
    Stroke(M,{.58,0.,18.77},.12,31.21,.85,Trim);
    Stroke(M,{.67,12.72,18.77},.1,4.82,.64,Poppy);
    Align(M,Start,{}, {-10.47,0.,1.65},{1.,0.,.23});
    Yaw(M,Base,{-117.,-206.,82.},8.);
    Tube(M,Cable,.28,6,4.,{{-117.,-222.,82.81},{-116.,-231.,83.2},{-128.,-236.,57.},{-140.,-216.,70.}});
}

inline void Backline(Mesh& M)
{
    const auto A=M.Vertices.size();
    for (double S:{-1.,1.}) PosadkaDuet::Set::Detail::Sound(M,S);
    PosadkaSoundcheck::Van::Detail::Crate(M,65.,-169.,36.,85.,72.);
    Yaw(M,A,{},180.);
    const auto Rack=M.Vertices.size();
    PosadkaSoundcheck::Van::Detail::Crate(M,89.,186.,29.,99.,58.);
    Yaw(M,Rack,{},180.);
    // Стереоусилитель на левом кейсе. Рукояти, стёкла шкал и пара выходов.
    Shell(M,{-140.,-186.,70.},Axis::Back,83.,24.,46.,2.1,Panel,3,.71);
    Plaque(M,{-94.1,-186.,70.},81.,22.,1.,1.34,Trim,3,Axis::Back);
    for (double S:{-1.,1.})
    {
        const double Y=-186.+22.*S;
        for (int I=0;I<8;++I)
            Stroke(M,{-92.8,Y+8.*S,62.+I*2.21},.74,15.,1.28,Cable);
        M.Part({-93.2,Y-7.5*S,69.},Axis::Back,0.,0.,5,
            {{0.,5.,-62.,Cable},{1.,4.8,19.,Cable},{2.,4.,21.,Nickel},{4.,3.71,12.,Steel},{4.3,3.25,73.,Panel}});
        Stroke(M,{-88.81,Y-7.5*S,71.3},.22,.44,1.95,Porcelain);
        for (int I=0;I<8;++I)
            Stroke(M,{-92.8,-186.+3.*S,63.+I*1.89},.65,4.,1.29,I>5 ? Cable:I==5 ? Sun:Jade);
        Tube(M,Cable,.69,7,17.,{{-140.,Y,74.},{-167.,Y,49.},{-165.,Y,.74},{-115.,Y-45.,.74}});
    }
    Laptop(M);
    for (int I=0;I<6;++I)
    {
        const double Z=82.71+1.42*I;
        Tube(M,Cable,.71,7,17.,{{-117.,-148.,Z},{-101.,-154.,Z},{-101.,-176.,Z},
            {-122.,-183.,Z},{-136.,-169.,Z},{-127.,-149.,Z},{-117.,-148.,Z}});
    }
    // Уводим экран из-за стойки Царёва на диагональном отъезде камеры.
    Yaw(M,Rack,{0.,-22.,0.},0.);
}
}

inline Mesh Stage()
{
    Mesh M;
    Detail::Deck(M);
    Detail::Canopy(M);
    Detail::Backdrop(M);
    Detail::Lighting(M);
    Detail::Backline(M);
    return M;
}

inline Mesh Stand(bool Friend)
{
    using namespace Detail;
    const double S=Friend ? 1.:-1.,Y=S*88.;
    auto M=PosadkaSoundcheck::Van::Microphone();
    PosadkaMedic::Van::FaceOut(M,0,-1.); // Из лотка фургона в продольные координаты рукояти.
    const Point Head{31.,S*73.,154.};
    const auto Aim=Unit({-15.,-S*15.,5.});
    Align(M,0,{7.52,187.,136.2},Head,Aim);
    M.Part({46.,Y,0.},Axis::Top,0.,0.,5,{{1.,1.48,-65.,Rubber},{7.,1.54,0.,Panel},
        {8.,2.19,-23.,Trim},{14.,2.19,0.,Wire},{15.,1.43,37.,Wire},{88.,1.43,0.,Cable},
        {88.5,1.73,-33.,Trim},{90.,1.74,0.,Steel},{95.,1.74,0.,Wire},
        {96.,1.18,41.,Trim},{144.,1.18,0.,Steel},{145.,1.54,-32.,Trim},{147.,1.52,24.,Wire}});
    for (int I=0;I<3;++I)
    {
        const auto A=M.Vertices.size();
        Tube(M,Trim,.94,9,0.,{{0.,0.,11.},{21.,0.,1.6}});
        Tube(M,Steel,.48,8,0.,{{0.,0.,4.},{9.,0.,6.9}});
        Tube(M,Rubber,1.59,12,0.,{{18.,0.,1.59},{22.,0.,1.59}});
        Yaw(M,A,{46.,Y,0.},120.*I);
    }
    const auto Clip=Minus(Head,Scale(Aim,13.));
    Tube(M,Trim,1.19,10,0.,{{46.,Y,145.},Clip});
    Tube(M,Wire,1.93,14,0.,{Plus(Clip,Scale(Aim,2.1)),Minus(Clip,Scale(Aim,2.1))});
    Tube(M,Nickel,1.12,12,0.,{Minus(Head,Scale(Aim,20.2)),Minus(Head,Scale(Aim,24.1))});
    Tube(M,Cable,.34,8,6.,{Minus(Head,Scale(Aim,24.)),{54.,Y+8.*S,146.},{48.,Y+2.*S,129.},
        {47.,Y+S*1.47,88.},{46.,Y+S*2.2,14.},{51.,Y+S*6.,.46},{58.,Y+32.*S,.46},
        {28.,Y+85.*S,.46},{-37.,Y+102.*S,.46},{-90.,Y+111.*S,.46}});
    for (double H:{47.,123.})
        Tube(M,Wire,1.99,12,0.,{{46.,Y,H},{46.,Y,H+1.08}});
    if (!Friend)
    {
        Shell(M,{47.,-97.,108.},Axis::Top,13.,12.,.8,.87,Trim);
        Shell(M,{46.,Y,107.6},Axis::Top,6.2,4.6,1.5,.92,Wire);
        for (double D:{-1.,1.}) Stroke(M,{47.+5.7*D,-97.,109.1},.55,12.3,1.2,Steel);
        Stroke(M,{47.,-103.2,109.1},11.9,.51,1.21,Steel);
    }
    return M;
}

inline Mesh Coin()
{
    auto M=PosadkaSpare::Set::Coin();
    Detail::Yaw(M,0,{47.,-97.,108.8},180.);
    return M;
}

inline Mesh Strap()
{
    using namespace Detail;
    Mesh M;
    // Буксировочная лента из №47. Рулон на ребре, ходовой конец свисает с кофра.
    M.Part({-95.,169.,72.},Axis::Top,0.,0.,12,{{0.,12.12,-64.,Webbing},{4.72,12.12,0.,Webbing},
        {4.92,11.95,70.,Webbing},{4.92,4.,90.,Webbing},{4.62,3.71,143.,Elm},{.1,3.71,179.,Grain}});
    for (int I=0;I<13;++I)
    {
        const double R=4.3+.61*I;
        Drapery(M,42,1,[=](double U,double V)
        {
            return Point{-95.+(R+.16*V)*std::cos(U*2.*Pi),169.+(R+.16*V)*std::sin(U*2.*Pi),76.95};
        },[](double,double){return Shade(Webbing,.48);});
    }
    // Складка перед краем и свободный конец с крюком.
    Stroke(M,{-78.95,181.08,74.35},32.34,.42,4.7,Webbing);
    Stroke(M,{-62.83,181.08,71.9},.69,4.71,9.4,Webbing);
    Stroke(M,{-62.83,181.08,51.58},.65,4.71,31.28,Webbing);
    Tube(M,Steel,.82,10,4.,{{-62.5,181.33,36.4},{-61.3,181.33,30.3},{-56.8,181.33,28.1},
        {-54.,181.33,32.2},{-55.1,181.33,33.7}});
    return M;
}
}
