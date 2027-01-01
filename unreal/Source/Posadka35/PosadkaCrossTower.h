// №93. Вход в вымышленную башню у «Севера», после выхода из лифта.
// Сантиметры UE. +X к улице. Ноль по высоте общий для плит и проезда.
#pragma once
#include "PosadkaSummitDeck.h"

namespace PosadkaCross::Tower
{
using PosadkaStory::Handset::Mesh;

namespace Detail
{
using namespace PosadkaSummit::Deck::Detail;
using PosadkaStarlet::Room::Craft::Pen;

constexpr Finish Granite{0x44474b,.52f,.06f},Bitumen{0x23262c,.56f,.018f},
    Dawn{0x1e304c,.97f,.002f},Frost{0xb9daff,.28f,.012f},
    Brick{0x54382e,.86f,.02f},Plaster{0x696051,.88f,.012f};

// Низкая фаска по кромке плиты. На открытом месте вода собирается пятнами,
// под козырьком отпечатки шин и мокрый след уступают место сухому камню.
inline void Surface(Mesh& M,Noise& N,Point At,double W,double H,int Nx,int Ny,bool Road)
{
    const double Grain=.87+.16*N.Next();
    const auto Coord=[&](int I,int Count,double Length)
    {
        if (Road) return Length*I/Count;
        if (!I) return .15;
        if (I==Count) return Length-.15;
        return .46+(Length-.92)*(I-1)/(Count-2);
    };
    for (int J=0;J<=Ny;++J) for (int I=0;I<=Nx;++I)
    {
        const double X=At.X+Coord(I,Nx,W),Y=At.Y+Coord(J,Ny,H);
        const double Wetness=std::clamp(.48+.29*std::sin(.027*X+.011*Y)
            +.31*std::sin(.034*Y-.013*X)+.21*std::sin(.061*X+.043*Y),0.,1.)
            *(Road ? 1.:std::clamp(.75+.003*X+.002*std::abs(Y),.16,1.));
        const double Track=Road ? std::exp(-.0017*std::pow(std::abs(X-909.)-74.,2))
            :std::exp(-.00011*Y*Y);
        auto F=Tone(Road ? Bitumen:Granite,Grain*(.94+.16*N.Next()-.27*Wetness-.16*Track));
        F.Rough=float(.54+.12*N.Next()-.47*Wetness-.05*Track);
        const double A=Road ? 0.:.49*((I==Nx)-(I==0)),B=Road ? 0.:.49*((J==Ny)-(J==0));
        const double D=.052-.043*Wetness;
        const auto K=Mesh::Index(M.Vertices.size()),Row=Mesh::Index(Nx+1);
        M.Add({X,Y,(A!=0. || B!=0.) ? -.24:0.},Unit({A+D*(N.Next()-.5),B+D*(N.Next()-.5),1.}),F);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Row-1,K-1,K,K-Row-1,K,K-Row});
    }
}

inline void Forecourt(Mesh& M)
{
    Noise N{936012};
    Stroke(M,{110.,0.,-6.},900.,2640.,11.46,Mastic);
    for (int J=-22;J<=22;++J) for (int I=0;I<10;++I)
    {
        const double Y=std::max(-1320.,60.*J-30.);
        Surface(M,N,{-340.+90.*I,Y,0.},90.,std::abs(J)==22 ? 30.:60.,6,5,false);
    }
    // Щелевые водоприёмники в обойме, глубина до дна 14 см.
    Stroke(M,{572.,0.,-15.},24.,2640.,2.,Mastic);
    for (double X:{561.,583.}) Stroke(M,{X,0.,-7.},2.,2640.,14.,Trim);
    for (int I=-11;I<11;++I)
    {
        const double Y=120.*I;
        Stroke(M,{572.,Y+60.,-3.},1.2,119.3,3.,Frame);
        Stroke(M,{572.,Y+2.,-2.},20.,4.,4.,Zinc);
        for (int J=1;J<24;++J)
            Stroke(M,{572.,Y+2.+5.*J,-1.5},20.,2.24,3.,Tone(Trim,.83+.34*N.Next()));
    }
}

// Профили, фурнитура и светильники смотрят в локальный −X, затем
// поворачиваются к проезду вместе с тамбуром.
inline void Entrance(Mesh& M)
{
    const auto Start=M.Vertices.size();
    Stroke(M,{337.,0.,166.},32.,2200.,332.,Basalt);
    Stroke(M,{317.,0.,262.},9.,224.,43.,Frame);
    Stroke(M,{313.,0.,242.},10.,224.,5.,Brass);
    for (double S:{-1.,1.})
    {
        const double Y=55.5*S;
        Stroke(M,{318.,Y,120.},5.8,110.,239.,Mastic);
        Shell(M,{315.1,Y,120.},Axis::Face,109.4,238.,5.,1.5,Brass,4,.48);
        Plaque(M,{310.1,Y,129.},98.,205.,1.2,1.3,Frame);
        Plaque(M,{308.9,Y,129.},93.,200.,.72,.87,Rain);
        for (double Z:{95.,101.}) Stroke(M,{308.,Y,Z},.5,93.,1.1,Flax);
        for (int J=0;J<6;++J) Stroke(M,{309.9,Y,5.+3.2*J},.6,98.,.47,Edge);
        Tube(M,Edge,1.91,18,5.,{{308.2,17.*S,70.},{298.,17.*S,70.},
            {298.,17.*S,162.},{308.2,17.*S,162.}});
        for (double Z:{70.,162.})
        {
            Disk(M,{308.2,17.*S,Z},3.91,1.1,Brass,6);
            Disk(M,{307.1,17.*S,Z},2.85,1.,Edge,6);
        }
        for (double Z:{23.,116.,212.})
            Tube(M,Zinc,1.81,16,0.,{{310.,110.9*S,Z},{310.,110.9*S,Z+12.}});
        Stroke(M,{315.,175.*S,164.},12.,127.,328.,Mastic);
        for (int J=0;J<6;++J)
            Stroke(M,{305.,175.*S,27.+54.*J},8.,126.5,53.51,Tone(Slate,.79+.055*J));
        Sconce(M,{301.,199.*S,181.});
        for (int J=0;J<4;++J)
        {
            const double T=S*(116.+5.*J);
            Stroke(M,{299.,T,139.},6.,2.4,278.,Brass);
            Stroke(M,{295.8,T,139.},.4,2.1,278.,Edge);
        }
        Stroke(M,{298.,232.*S,163.},15.,11.,326.,Frame);
        Tube(M,Zinc,4.8,16,6.,{{282.,246.*S,5.},{293.,246.*S,18.},
            {293.,246.*S,285.},{282.,246.*S,296.}});
        for (double Z:{29.,141.,260.}) Stroke(M,{302.,246.*S,Z},20.,12.,3.,Frame);
        // Витрины первого этажа. Вертикальные ламели и цоколь над швом.
        for (int I=0;I<6;++I)
        {
            const double T=(314.+142.*I)*S;
            Stroke(M,{318.,T,159.},5.,137.9,274.,Tone(Rain,.74+.14*(I%3)));
            for (double Z:{26.,224.,292.}) Stroke(M,{311.,T,Z},10.,142.,6.,Frame);
            Stroke(M,{309.,T+S*70.,152.},14.,8.,304.,Frame);
            for (int K=0;K<3;++K)
            {
                const double L=T+S*(21.+15.*K);
                Stroke(M,{296.,L,161.},30.,2.94,270.,Brass);
                Stroke(M,{280.,L,161.},2.,3.11,270.,Edge);
            }
            Stroke(M,{300.,T,11.},43.,141.4,22.,Granite);
        }
    }
    Shell(M,{301.,156.,180.},Axis::Face,37.,39.,3.4,1.85,Brass,4,.56);
    Plaque(M,{297.6,156.,180.},34.,36.,1.2,1.4,Frame);
    Pen{M,{296.32,156.,180.}}.Text(U"11",18.,Edge);
    Shell(M,{301.,-156.,124.},Axis::Face,21.,35.,4.,2.,Brass,4,.51);
    Plaque(M,{297.,-156.,124.},18.,32.,1.,1.6,Glass);
    for (int I=-1;I<=1;++I) for (int J=-1;J<=2;++J)
        Plaque(M,{296.,-156.+I*4.52,119.+4.11*J},3.71,3.24,.59,.75,Zinc);
    Disk(M,{296.,-156.,134.},1.32,.3,Cyan);
    // Подшивка из ореха, световой паз и пара подвесов.
    Shell(M,{165.,0.,285.},Axis::Top,584.,300.,16.,6.8,Frame,5,1.9);
    Shell(M,{165.,0.,301.},Axis::Top,589.,305.,3.,7.,Brass,5,.74);
    for (int I=-14;I<=14;++I)
        Stroke(M,{165.,19.71*I,283.},293.,19.2,4.,Tone(Walnut,1.+.07*(I%4)));
    for (double S:{-1.,1.})
    {
        Tube(M,Trim,2.5,16,0.,{{41.,269.*S,304.},{319.,269.*S,420.}});
        for (double X:{75.,220.})
        {
            Shell(M,{X,153.*S,281.},Axis::Bottom,74.,13.,3.,3.4,Brass,4,.43);
            Plaque(M,{X,153.*S,278.},69.,8.,2.,2.4,Quartz,4,Axis::Bottom);
        }
    }
    Yaw(M,Start,{0.,0.,0.},180.);
    Bays(M,2200.,12,{-302.,0.,3820.},180.);
    Stroke(M,{-401.,0.,2073.},169.,2200.,3482.,Frame);
    Stroke(M,{-316.,0.,325.},28.,2204.,13.,Slate);
}

inline void Lantern(Mesh& M,double Y)
{
    M.Part({1272.,Y,12.},Axis::Top,0.,0.,6,{{0.,19.,-75.,Frame},{4.,19.,0.,Frame},
        {6.,13.,68.,Zinc},{55.,12.,0.,Frame},{60.,8.,38.,Zinc},{501.,5.,0.,Frame},
        {507.,4.,16.,Zinc},{508.,1.,81.,Trim}});
    Tube(M,Trim,3.1,14,28.,{{1272.,Y,488.},{1246.,Y,528.},{1127.,Y,528.}});
    Tube(M,Zinc,1.71,10,0.,{{1272.,Y,468.},{1170.,Y,528.}});
    Shell(M,{1120.,Y,531.},Axis::Bottom,26.,74.,12.,9.,Frame,5,2.);
    Shell(M,{1120.,Y,519.},Axis::Bottom,21.,65.,4.,8.,Frost,5,1.32);
}

inline void Roadside(Mesh& M)
{
    Noise N{934602};
    Surface(M,N,{584.,-1320.,0.},656.,2640.,36,138,true);
    Stroke(M,{1630.,0.,4.},780.,7800.,16.,Slab);
    for (int I=-19;I<19;++I)
        Stroke(M,{1251.,100.*I+50.,5.},25.,99.46,17.,Tone(Granite,.86+.23*N.Next()));
    for (double Y:{385.,-870.,1660.,-2160.}) Lantern(M,Y);
    for (double S:{-1.,1.})
    {
        Stroke(M,{450.,2760.*S,-7.},1580.,2880.,14.,Bitumen);
        for (int I=0;I<6;++I)
            Stroke(M,{918.,S*(1420.+428.*I),.045},11.,142.,.08,Tone(Chalk,.51+.18*N.Next()));
    }
    // Сменные секции ограды над каменным парапетом.
    Stroke(M,{1580.,0.,37.},39.,5850.,50.,Slate);
    Stroke(M,{1580.,0.,64.},44.,5850.,4.,Granite);
    for (int I=-13;I<=13;++I)
    {
        const double Y=220.*I;
        Stroke(M,{1580.,Y,125.},18.,18.,118.,Frame);
        Stroke(M,{1580.,Y,186.},21.,21.,4.,Trim);
        if (I==13) break;
        for (double Z:{78.,151.}) Stroke(M,{1580.,Y+110.,Z},5.,202.,5.,Trim);
        for (int K=1;K<14;++K)
            Stroke(M,{1576.,Y+K*(220./14.),119.},3.,3.,101.,Frame);
    }
}

// Дальний квартал за оградой. Отдельные откосы, фрамуги и тёплые окна.
// Локальная декорация не участвует в дорожной сети Харовска.
inline void Block(Mesh& M,Noise& N,Point At,double Angle,int BaysWide,int Floors)
{
    const auto Begin=M.Vertices.size();
    const double W=305.*BaysWide,H=70.+304.*Floors;
    const double Light=.53+.39*N.Next();
    const auto Wall=Tone(N.Next()>.5 ? Brick:Plaster,Light);
    Stroke(M,{425.,0.,H*.5},850.,W,H,Wall);
    Stroke(M,{425.,0.,H+11.},879.,W+34.,22.,Slate);
    Stroke(M,{294.,.2*W,H+60.},112.,76.,76.,Frame);
    for (int I=0;I<Floors;++I)
    {
        const double Z=242.+304.*I;
        Stroke(M,{-5.,0.,Z+121.},10.,W,12.,Slate);
        for (int J=0;J<BaysWide;++J)
        {
            const double Y=305.*(J+.5)-W*.5;
            const double L=N.Next();
            const auto F=L<.72 ? Rain:Tone(L<.77 ? Frost:Quartz,.49+.51*N.Next());
            Stroke(M,{-3.,Y,Z},6.,166.,159.,Frame);
            Stroke(M,{-7.,Y,Z},2.,146.,142.,F);
            Stroke(M,{-10.,Y+19.,Z},4.,8.,142.,Slate);
            Stroke(M,{-10.,Y,Z+33.},4.,146.,7.,Slate);
            Stroke(M,{-12.,Y,Z-80.},24.,182.,8.,Granite);
        }
    }
    Yaw(M,Begin,At,Angle);
}

inline void Night(Mesh& M)
{
    Noise N{935204};
    Block(M,N,{2020.,-1570.,0.},0.,5,3);
    Block(M,N,{2310.,540.,0.},0.,7,4);
    Block(M,N,{1990.,2650.,0.},0.,5,2);
    for (double S:{-1.,1.})
        Block(M,N,{400.,S*3890.,0.},90.*S,9,S>0. ? 3:5);
    Stroke(M,{0.,0.,-21.},14200.,14200.,10.,Bitumen);
    // Закрытый сверху купол с высветлением у горизонта.
    constexpr int Count=80;
    for (int J=0;J<=12;++J) for (int I=0;I<=Count;++I)
    {
        const double T=I*2.*Pi/Count,V=-.09+J*.135;
        const Point D{std::cos(V)*std::cos(T),std::cos(V)*std::sin(T),std::sin(V)};
        const double Glow=.21+std::exp(-10.*V*V)*(.94+.12*std::sin(T*6.+8.*V));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(Scale(D,8500.),Scale(D,-1.),Tone(Dawn,Glow));
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Count-2,K-Count-1,K,K-Count-2,K,K-1});
    }
    const auto Pole=Mesh::Index(M.Vertices.size());
    M.Add({0.,0.,8500.},{0.,0.,-1.},Tone(Dawn,.21));
    for (int I=0;I<Count;++I) M.Indices.insert(M.Indices.end(),{Pole-I-2,Pole-I-1,Pole});
}
}

inline Mesh Porch()
{
    Mesh M;
    Detail::Forecourt(M);
    Detail::Entrance(M);
    return M;
}

inline Mesh Street()
{
    Mesh M;
    Detail::Roadside(M);
    Detail::Night(M);
    return M;
}
}
