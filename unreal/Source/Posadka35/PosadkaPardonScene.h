// №90. Ночной сквер, окно выдачи и прежний пентхаус Гоши.
// Все движения реквизита задаёт PosadkaPardonProps.h.
#pragma once
#include "PosadkaPardonStage.h"
#include "PosadkaPardonCraft.h"
#include "PosadkaGiftSet.h"

namespace PosadkaPardon
{
namespace Workshop
{
constexpr Finish Ruby{0x6d1a16,.73f,.012f},Patina{0x1d4340,.51f,.19f},
    Sand{0x75655a,.77f,.01f},Rain{0x252629,.38f,.04f},Slate{0x232832,.74f,.038f},
    Stone{0x434042,.84f,.021f},Ochre{0xa14f1e,.64f,.01f},Butter{0xdfb775,.32f,.06f};

inline void Square(Mesh& M)
{
    Stroke(M,{-336.,0.,-7.7},2200.,2620.,12.,Slate);
    Noise G{9011};
    for (int J=0;J<22;++J)
        for (int K=-16;K<16;++K)
        {
            const double X=93.-J*44.,Y=K*44.+22.*(J%2);
            const bool Flood=std::sin(.023*X+1.44*std::cos(Y*.031))+.84*std::cos(.033*Y)>.49;
            const auto F=Shade(Flood ? Rain:K%7 ? Stone:Sand,.62+.61*G.Next());
            Shell(M,{X,Y,-2.6},Axis::Top,43.72,43.73,2.6,1.17,F,2,.39);
        }
    for (double X:{-573.,-214.})
    {
        for (double Y:{-57.,57.})
        {
            const auto F=Rim;
            Tube(M,F,3.2,12,13.,{{X-19.,288.+Y,4.},{X-26.,288.+Y,58.},{X+31.,288.+Y,58.},{X+27.,288.+Y,4.}});
            Tube(M,F,2.56,11,12.,{{X-31.,288.+Y,83.},{X-22.,288.+Y,38.},{X+31.,288.+Y,38.}});
            for (double D:{-20.,27.})
                Shell(M,{X+D,288.+Y,0.},Axis::Top,8.,15.,5.44,1.7,Cloth,4,.27);
        }
        for (int J=0;J<6;++J)
        {
            Shell(M,{X+J*8.-17.,288.,40.},Axis::Top,159.,7.6,4.,1.12,Old::Honey,3,.52);
            if (J<4) Shell(M,{X-19.-J*2.,288.,51.+9.38*J},Axis::Back,159.,9.,3.7,1.12,Old::Cedar,3,.52);
        }
    }
    for (double X:{-683.,-338.,-57.})
    {
        const double Y=409.;
        M.Part({X,Y,0.},Axis::Top,0.,0.,12,{{0.,21.,-85.,Cloth},{2.,21.,0.,Cloth},
            {6.,18.,51.,Rim},{13.,12.,19.,Patina},{51.,8.,9.,Rim},{57.,5.,25.,Rim},{292.,3.7,0.,Patina},
            {305.,12.,-31.,Rim},{309.,14.,0.,Plating},{313.,13.,21.,Rim},{353.,17.,-4.,Torch},
            {357.,22.,0.,Rim},{360.,21.,41.,Patina},{371.,5.,44.,Rim},{378.,3.,74.,Plating}});
        for (int J=0;J<7;++J)
        {
            const double C=std::cos(J*Pi*2./7.),S=std::sin(J*Pi*2./7.);
            Tube(M,Patina,1.04,8,0.,{{X+13.*C,Y+13.*S,311.},{X+18.*C,Y+18.*S,354.}});
        }
    }
    for (int I=0;I<465;++I)
    {
        const double X=-700.+781.*G.Next(),Y=-513.+977.*G.Next();
        const double A=G.Next()*Pi*2.,C=std::cos(A),S=std::sin(A);
        const auto F=Shade(G.Next()>.36 ? Ochre:Old::Olive,.24+.85*G.Next());
        Drapery(M,3,4,[&](double U,double V)
        {
            const double D=V*8.,W=(U-.5)*(.15+5.2*std::sin(V*Pi));
            return Point{X+C*D-W*S,Y+S*D+W*C,.14+.59*std::sin(Pi*V)+.12*W*W};
        },[&](double U,double){return Shade(F,.62+.38*U);});
    }
}

inline void Buildings(Mesh& M)
{
    PosadkaGift::Set::Detail::Outskirts(M);
    Noise R{9032};
    for (int J=-5;J<=5;++J)
    {
        const double Y=J*267.,X=-1240.+R.Next()*62.,D=501.+172.*R.Next();
        Stroke(M,{X,Y,D*.5},206.,263.,D,Shade(Slate,.74+.51*R.Next()));
        for (int K=0;K<3;++K) for (double S:{-66.,66.})
        {
            const auto F=R.Next()>.72 ? Butter:Night;
            Stroke(M,{X+104.,Y+S,98.+160.*K},4.,78.,114.,F);
            Stroke(M,{X+107.,Y+S,98.+160.*K},4.,5.,114.,Cloth);
            Stroke(M,{X+107.,Y+S,121.+160.*K},4.,76.,5.,Cloth);
        }
    }
}
inline void Kiosk(Mesh& M)
{
    Stroke(M,{137.,0.,151.},57.,1331.,314.,Slate);
    for (double S:{-1.,1.})
    {
        Stroke(M,{94.,S*374.,141.},42.,574.,287.,Sand);
        for (int I=0;I<21;++I)
        {
            const double Z=7.+13.41*I;
            Stroke(M,{71.46,S*374.,Z},3.6,575.,13.01,Z<42. ? Rain:Shade(Sand,.94+.054*std::sin(Z)));
        }
        for (int J=0;J<2;++J)
        {
            const double Y=(228.+J*270.)*S;
            Shell(M,{67.,Y,158.},Axis::Face,149.,147.,6.,3.37,Patina,4,.71);
            Plaque(M,{60.9,Y,158.},140.,139.,3.,1.,Night);
            for (int I=0;I<19;++I)
            {
                const auto F=Shade(Rim,.6+.3*std::cos(I*3.4));
                Shell(M,{58.,Y,94.+I*7.11},Axis::Face,137.,6.92,2.3,.71,F,3,.39);
                Stroke(M,{55.51,Y,94.57+I*7.11},.71,135.,.5,Steel);
            }
        }
        Shell(M,{66.,83.*S,146.},Axis::Face,11.,266.,7.,1.3,Patina,4,.45);
        Stroke(M,{64.,S*274.,279.},92.,553.,9.,Patina);
    }
    Stroke(M,{78.,0.,50.},20.,161.,100.,Patina);
    for (int I=-5;I<=5;++I)
        Shell(M,{69.,I*14.,52.},Axis::Face,13.62,83.,3.,.64,Shade(Patina,.81+.09*I),2,.36);
    Shell(M,{69.,0.,238.},Axis::Face,167.,42.,12.,4.,Rim,6,.71);
    Plaque(M,{56.81,0.,238.},162.,37.,2.,2.,Patina);
    Type(M,{54.67,0.,238.},U"ВЫДАЧА",13.2,Butter,false);
    Shell(M,{42.,0.,265.},Axis::Top,173.,65.,4.,2.,Slate,5,.61);
    Shell(M,{24.,0.,262.},Axis::Top,119.,18.,3.,2.27,Torch,5,.33);
}
inline void Booth(Mesh& M)
{
    // У стола и накопителя общая плоскость опоры. Сервисная щель под экраном 19 см.
    Shell(M,{67.,0.,Level-4.},Axis::Top,159.,84.,4.,2.,Rim,5,.73);
    Shell(M,{67.,0.,Level-1.},Axis::Top,158.4,83.9,.97,2.,Old::Slate,5,.32);
    for (double S:{-1.,1.})
    {
        const double Y=69.*S;
        Tube(M,Rim,1.68,12,1.6,{{29.,Y,98.},{65.,Y,57.}});
        Tube(M,Steel,.67,9,0.,{{34.,Y,102.8},{34.,Y,103.2}});
        Shell(M,{69.,S*55.,112.6},Axis::Face,46.,19.2,5.,1.,Patina,3,.37);
    }
    for (int I=-4;I<=4;++I)
        Tube(M,Rim,.31,8,0.,{{26.,I*9.,101.52},{24.41,I*9.,101.52}});
    for (double Z:{124.,215.})
    {
        Shell(M,{68.,0.,Z},Axis::Face,163.,6.,7.,.8,Patina,4,.37);
        for (int K=-4;K<=4;++K)
            Tube(M,Steel,.73,10,0.,{{60.4,K*17.,Z},{61.6,K*17.,Z}});
    }
    for (double Y:{-76.,-46.,49.,76.}) Stroke(M,{64.,Y,170.},8.,4.,86.,Patina);
    Shell(M,{60.,-49.,150.},Axis::Face,23.,32.,8.,1.65,Harness,5,.48);
    Plaque(M,{51.94,-49.,150.},21.,30.,1.01,1.14,Rim);
    for (int J=-4;J<=4;++J)
    {
        const double W=std::sqrt(25.-J*J);
        Shell(M,{50.86,-49.,154.+J*1.72},Axis::Face,3.11*W,.86,.27,.43,Paddle,4);
    }
    PosadkaStarlet::Room::Craft::Disk(M,{50.86,-49.,141.},2.59,1.12,Plating);
    PosadkaStarlet::Room::Craft::Disk(M,{49.74,-49.,141.},2.22,.17,EnamelRed);
}
inline Mesh Shadow()
{
    Mesh M;
    Drapery(M,142,71,[](double U,double V)
    {
        return Point{68.5+.032*std::sin(240.*U+V),268.*U-134.,122.+92.*V};
    },[](double U,double V)
    {
        const double Y=268.*U-150.,Z=122.+92.*V;
        const double X=Y+1.43*std::sin(Z*.65)+.76*std::sin(Y*.44+Z*.32);
        const double H=std::hypot(X/12.,(Z-166.)/13.);
        const double B=std::hypot((X-1.)/35.,(Z-124.)/29.);
        const double N=std::hypot(X/8.,(Z-151.)/16.);
        const double Peak=std::hypot((X+4.)/18.,(Z-174.)/6.3);
        return Shade(Butter,(.73+.19*V+.05*std::sin(351.*U+V))*
            (.59+.44*std::tanh(5.*(std::min({B,N,H,Peak})-1.))));
    });
    return M;
}

inline Mesh CallScreen(int I)
{
    Mesh M;
    if (I==Cursor)
    {
        Shell(M,{-.431,0.,-2.18},Axis::Face,3.21,.19,.012,.094,Signal,3);
        return M;
    }
    const auto Text=I==Warn ? U"УТЮГ":I==VoiceMail ? U"ГОЛОСОВОЕ":I==Lawyer ? U"ИЛЬЯ":U"ЗАПИСЬ";
    Type(M,{-.43,0.,1.94},Text,.76,Backlit,false);
    for (int K=-1;K<=1;++K)
    {
        for (int J=-7;J<=7;++J)
        {
            const double W=.18+.72*std::abs(std::cos(2.2*J+.68*K)+.31*std::sin(3.31*J));
            Shell(M,{-.427,K*3.86+.21*J,.16},Axis::Face,.132,1.7*W,.011,.064,
                J%3 ? Backlit:Signal,3);
        }
        if (I==Playback)
        {
            const char32_t Num[]={char32_t(U'2'+K),0};
            Type(M,{-.43,K*3.86,-1.54},Num,.72,Reflect,false);
        }
    }
    if (I!=Playback) Shell(M,{-.422,0.,-1.65},Axis::Face,4.,.55,.017,.27,EnamelRed,4);
    return M;
}
inline void ClockCase(Mesh& M)
{
    // Настенные часы с тремя гонгами и латунным маятником.
    const auto K=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,55.,119.,17.,3.,Old::Cedar,6,.69);
    Shell(M,{-17.1,0.,0.},Axis::Face,49.,113.,3.,3.,Plating,5,.79);
    Plaque(M,{-20.,0.,0.},47.,111.,1.32,2.,Night);
    for (double S:{-1.,1.})
    {
        Shell(M,{-11.,0.,59.*S},Axis::Top,61.,29.,4.,1.9,Old::Honey,5,.71);
        Tube(M,Old::Honey,1.92,14,0.,{{-21.,23.*S,-56.},{-21.,23.*S,58.}});
        Tube(M,Plating,.74,11,0.,{{-22.,23.*S,-41.},{-22.,23.*S,51.}});
    }
    M.Part({-21.,0.,28.},Axis::Face,0.,0.,23,{{0.,20.,-42.,Plating},{1.44,21.,0.,Plating},
        {3.12,20.,32.,Plating},{3.44,18.79,64.,Plating},{3.03,17.6,108.,Porcelain}});
    for (int J=0;J<60;++J)
    {
        const double A=J*Pi/30.;
        const auto Tip=[&](double D){return Point{-24.36,D*std::sin(A),28.+D*std::cos(A)};};
        Tube(M,Night,J%5 ? .126:.41,8,0.,{Tip(J%5 ? 15.81:13.41),Tip(16.8)});
    }
    Tube(M,Paddle,.88,12,0.,{{-25.,0.,28.},{-25.,-9.,28.}});
    Tube(M,Paddle,.57,12,0.,{{-26.,0.,28.},{-26.,0.,42.}});
    PosadkaStarlet::Room::Craft::Disk(M,{-24.,0.,28.},1.27,2.8,Plating);
    for (int J=-1;J<=1;++J)
        Tube(M,Rim,1.71,14,0.,{{-22.,8.*J,2.},{-22.,8.*J,-41.-J*5.}});
    Tube(M,Plating,.81,12,0.,{{-25.,0.,3.},{-25.,0.,-34.}});
    PosadkaStarlet::Room::Craft::Disk(M,{-25.,0.,-34.},9.21,2.8,Plating);
    PosadkaStarlet::Room::Craft::Disk(M,{-27.78,0.,-34.},7.75,1.,Old::Honey);
    PosadkaStarlet::Room::Craft::Disk(M,{-28.6,0.,-34.},7.12,.92,Plating);
    Yaw(M,K,{-277.,250.,147.},180.);
}
inline void EntryHall(Mesh& M)
{
    Stroke(M,{-285.,292.,161.},13.,218.,329.,Old::Cedar);
    Stroke(M,{-285.,-170.,161.},13.,464.,329.,Old::Cedar);
    Stroke(M,{-285.,123.,280.},13.,122.,100.,Old::Cedar);
    for (double Y:{60.,186.})
    {
        Shell(M,{-281.,Y,115.},Axis::Back,11.,231.,7.,1.23,Old::Honey,6,.67);
        Stroke(M,{-273.,Y,115.},2.,1.34,230.,Plating);
    }
    for (int J=0;J<25;++J)
    {
        const double Y=J*30.7-370.;
        if (Y>44. && Y<199.) continue;
        Stroke(M,{-277.,Y,165.},.83,1.31,320.,Brass);
    }
    ClockCase(M);
}
inline void Leaf(Mesh& M)
{
    Shell(M,{0.,60.,115.},Axis::Back,119.,229.,6.1,1.87,Old::Cedar,5,.71);
    for (int I=0;I<3;++I)
    {
        Shell(M,{6.,60.,39.+I*75.},Axis::Back,104.,61.,2.1,1.57,Brass,4,.52);
        Shell(M,{8.,60.,39.+I*75.},Axis::Back,102.,59.,2.85,1.41,Old::Honey,4,.49);
    }
    Tube(M,Plating,4.,18,0.,{{6.,104.,108.},{14.,104.,108.}});
    Tube(M,Plating,1.67,15,5.,{{13.,104.,108.},{21.,104.,108.},{21.,91.,108.}});
    for (double Z:{29.,116.,193.}) Tube(M,Rim,1.8,13,0.,{{3.,0.,Z},{3.,0.,Z+11.}});
}
}

inline PosadkaStory::Handset::Mesh Part(int I)
{
    namespace Detail=Workshop;
    namespace Grace=PosadkaGrace;
    PosadkaStory::Handset::Mesh M;
    switch (I)
    {
    case Plaza:Detail::Square(M);break;
    case Block:Detail::Buildings(M);break;
    case Foliage:
    {
        Detail::Noise G{901};
        for (double X:{-730.,-489.,-112.}) PosadkaGift::Set::Detail::Fir(M,{X,518.,0.},1.07,G);
        for (double Y:{-437.,-169.,12.,212.}) PosadkaGift::Set::Detail::Fir(M,{-794.,Y,0.},.81+G.Next()*.5,G);
        break;
    }
    case Office:Detail::Kiosk(M);break;
    case Window:Detail::Booth(M);break;
    case PaneShadow:return Detail::Shadow();
    case Phone:return PosadkaStory::Handset::Build();
    case Cursor:case Playback:case Warn:case Lawyer:case VoiceMail:return Detail::CallScreen(I);
    case Watch:return Detail::HostHand();
    case Drive:return PosadkaWharf::Part(PosadkaWharf::Drive);
    case Suite:case City:case Gallery:case Table:case Lamps:return Grace::Part(Grace::Suite+I-Suite);
    case Deck:case Supply:case Takeup:case Keycap:return Grace::Part(Grace::Deck+I-Deck);
    case Hall:Detail::EntryHall(M);break;
    case Door:Detail::Leaf(M);break;
    case Uniform:return Detail::Torso();
    case Helmet:return Detail::GuardHead();
    case Glove:return Detail::StopHand();
    case LeftThigh:case LeftShin:case RightThigh:case RightShin:
        return Detail::Leg(I==LeftShin || I==RightShin,I<RightThigh ? -1.:1.);
    }
    return M;
}
}
