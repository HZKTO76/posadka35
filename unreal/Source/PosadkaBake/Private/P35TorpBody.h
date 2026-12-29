// ВАЗ-2114 раннего выпуска. Все закрытые панели и стекло проходят одну
// карту размеров. Точки опоры зеркал и уплотнений до неё — в осях torp.
#pragma once
#include "P35SamaraDoors.h"
#include "P35SamaraBumpers.h"

namespace PosadkaBake::TorpBody
{
using Coachwork::Step;
using Coachwork::V3;
using Coachwork::FrontTrim::Match;
using Coachwork::FrontTrim::Finish;
using Vintage::Point;
using Vintage::Grid;

// У стоек сдвиг боковины достигает нескольких сантиметров. Переносим
// его на весь поперечный профиль стекла, рамки и уплотнений. Резкий
// переход через боковую полосу создавал вогнутые углы у водостока.
inline double ApertureX(double X,double A,double Z,double Formed,bool Sedan)
{
    if (Z<=78.) return Formed;
    const double R=std::min(A,74.)/72.;
    if (X>0.)
    {
        const double Window=Step(78.,93.,Z)*Step(1.,23.,X)*(1.-Step(106.,145.,X));
        const double V=(X-27.)/77.;
        const double Bow=Sedan ? 2.15-4.75*V-(1.8+5.8*V)*R*R
                              : 6.35-7.35*V-(3.5+1.8*V)*R*R;
        return std::lerp(Formed,X+Bow,Window);
    }
    if (!Sedan)
    {
        const double Hatch=Step(80.,96.,Z)*Step(62.,99.,-X)*(1.-Step(178.,197.,-X));
        return std::lerp(Formed,.70*X-47.9+1.28*R*R,Hatch);
    }
    const double Post=141.-1.65*(Z-102.);
    const double Pane=Step(85.,100.,Z)*Step(Post-32.,Post,-X)*(1.-Step(149.,174.,-X));
    return std::lerp(Formed,.933*X-8.42+.65*R*R,Pane);
}

inline V3 Form(V3 P)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    const double High=Step(90.,127.,Z);
    const double Flank=Step(50.-14.*High,68.-13.5*High,A);
    const double Back=Step(150.,190.,-X);
    const double Front=Step(155.,202.,X);
    // По рис. 53 из руководства 2113–2115. Ступицы +129 и −117,
    // бамперы +215 и −197,2. Нижняя часть задней двери огибает арку.
    const double Mid=Step(-80.,-30.,X)*(1.-Step(-30.,92.,X));
    const double Post=Step(-146.,-81.,X)*(1.-Step(-81.,-30.,X));
    const double Arch=Step(57.,90.,Z);
    const double Bottom=Step(52.,82.,Z);
    P.X+=Back*9.32+Front*2.68;
    P.X+=Flank*(16.*Mid-Post*(.7+23.*Arch)-
        6.2*Step(-23.,91.,X)*(1.-Step(93.,151.,X))*(.28+.72*Bottom));
    P.X+=.5*Step(84.,112.,-X)*(1.-Step(126.,156.,-X));
    P.X-=.5*Step(86.,118.,X)*(1.-Step(144.,166.,X));
    // Скруглённая кромка капота идёт выше верхнего угла блок-фары.
    const double Hood=Step(146.,201.,X)*(1.-Step(76.,91.,Z));
    // Коробка радиатора уходит за перегородку между двумя каналами.
    P.X-=7.2*Front*(1.-Step(34.,49.,A))*(1.-Step(34.,44.,Z));
    P.Z+=Hood*Step(60.,66.,Z)*(2.58-1.81*Step(44.,69.,A));
    P.Z-=4.12*Back*Step(49.,66.,Z)*(1.-Step(82.,101.,Z));
    P.Z-=1.30*Step(94.,141.5,Z);
    P.Y=Y*(1.-.051*Step(43.,68.,A))+std::copysign((98.5-101.9*.949)*Step(85.,101.9,A),Y);
    P.X=ApertureX(X,A,Z,P.X,false);
    return P;
}

// На углах проёмов после штамповки встречаются узкие треугольники,
// у которых сглаженная нормаль смотрит под поверхность. Локальный
// разрыв сглаживания не должен менять нормали соседних треугольников.
inline void FinishFaces(FRefinedSection& G,double MinDoubleArea=1.e-9)
{
    std::size_t Out=0;
    for (std::size_t I=0;I<G.Indices.size();I+=3)
    {
        uint32_t T[]={G.Indices[I],G.Indices[I+1],G.Indices[I+2]};
        const auto A=Point(G.Vertices[T[0]]);
        V3 N=(Point(G.Vertices[T[2]])-A).Cross(Point(G.Vertices[T[1]])-A);
        const double Len=std::sqrt(N.Dot(N));
        if (Len<=MinDoubleArea) continue;
        const auto Alignment=[&](uint32_t K)
        {
            const auto& V=G.Vertices[K];
            return N.Dot({V.Normal[0],V.Normal[1],V.Normal[2]});
        };
        if (Alignment(T[0])+Alignment(T[1])+Alignment(T[2])<0.)
        {
            std::swap(T[1],T[2]);
            N={-N.X,-N.Y,-N.Z};
        }
        for (auto K:T)
        {
            if (Alignment(K)<=0.)
            {
                FVertex Split=G.Vertices[K];
                Split.Normal[0]=float(N.X/Len);
                Split.Normal[1]=float(N.Y/Len);
                Split.Normal[2]=float(N.Z/Len);
                K=uint32_t(G.Vertices.size());
                G.Vertices.push_back(Split);
            }
            G.Indices[Out++]=K;
        }
    }
    G.Indices.resize(Out);
}

inline bool Door(int Panel,FRefinedSection& Trim)
{
    using namespace SamaraDoors;
    if (Panel>0 && (Panel<10 || Panel>13)) return true;
    if (Panel<=0 && !InsidePost(Trim,false)) return false;
    Vintage::Remove(Trim,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        const bool Belt=Match(V,.50,0.) && V.Color[0]==4 && std::abs(Y)>79. &&
            Z>41. && Z<55. && X>=-81. && X<=93.;
        const bool Vent=X< -112. && Z>94. && Match(V,.51,0.) && (V.Color[0]==3 || V.Color[0]==7);
        return Vent || Belt || OriginalMirror(V,false) || OriginalHandle(V) || OriginalSeal(V,false);
    });
    for (int S:{-1,1})
    {
        const Opening Frame{3,S,WindowFrame::Profiles[3]};
        if (Panel<=0) { Seal(Trim,Frame,2); Post(Trim,Frame); }
        for (int J=0;J<2;++J)
        {
            if (Panel>=0 && Panel!=10+2*J+(S>0)) continue;
            Seal(Trim,Frame,J);
            if (!J) Mirror(Trim,Frame);
        }
    }
    return true;
}

// Площадки ручек меряются на уже отштампованных наружных листах.
// Под нагруженной пяткой замка находится собственная опорная чашка.
inline bool Handles(int Panel,const FRefinedSection& Skin,FRefinedSection& Trim,bool Sedan=false)
{
    for (int S:{-1,1}) for (int K=0;K<2;++K)
    {
        if (Panel>=0 && Panel!=10+2*K+(S>0)) continue;
        const double X=K ? -86.2 : -.3,Height=Sedan ? 83.8 : 79.5;
        const auto Start=Trim.Vertices.size();
        if (!SamaraDoors::Pull(Trim,Skin,S,!K,{X-7.,X+7.,Height-3.5,Height+3.5})) return false;
        for (auto I=Start;I<Trim.Vertices.size();++I)
        {
            auto& V=Trim.Vertices[I];
            const double Reach=std::abs(double(V.Position[1]));
            double End=Reach-.89*Step(79.,83.25,Reach);
            if (Sedan) End-=.415*std::max(0.,End-80.94);
            V.Position[1]=float(S*End);
        }
    }
    return true;
}

inline bool Band(int Panel,FRefinedSection& Paint,FRefinedSection& Trim,
                 V3 (*Station)(V3)=Form,bool Sedan=false)
{
    // На каждой створке свой молдинг. Профиль продолжается по крылу
    // до выреза колеса. Возврат края на торец оставляет зазор для двери.
    constexpr Finish Dark{0x090a0b,.60f,.04f},Grey{0x101113,.57f,.04f},Lip{0x1a1c1e,.47f,.055f};
    struct Level {double Z,Y;Finish F;};
    constexpr Level Rows[]={{50.76,77.6,Dark},{50.64,80.92,Dark},{50.46,81.55,Lip},
        {50.17,81.81,Lip},{49.61,82.,Grey},{47.6,82.14,Grey},{42.,82.12,Grey},
        {39.82,82.01,Grey},{39.26,81.87,Grey},{38.93,81.71,Dark},{38.66,81.21,Dark},{38.65,77.,Dark}};
    for (int S:{-1,1})
    {
        const int Side=S>0;
        for (int Part:{12+Side,10+Side,8+Side})
        {
            if (Panel>=0 && Panel!=Part) continue;
            Grid(Trim,64,int(std::size(Rows))-1,[&](double U,double V)
            {
                const auto R=Rows[std::lround(V*(std::size(Rows)-1))];
                const double Edge=std::sqrt(35.7*35.7-(R.Z-28.)*(R.Z-28.));
                const double Rear=-117.+Edge+.76;
                const double Split=Station({Sedan ? -81.3 : -80.3,82.,R.Z}).X;
                const double Lead=Station({Sedan ? 93.3 : 92.3,82.,R.Z}).X;
                const double Middle=Sedan ? Station({-20.,82.,R.Z}).X : -14.;
                const double X0=Part>=12 ? std::max(Split,Rear)+.16 :
                                Part>=10 ? Middle+.18 : Lead+.42;
                const double X1=Part>=12 ? Middle-.18 :
                                Part>=10 ? Lead-.12 : 129.-Edge-.58;
                const double X=std::lerp(X0,X1,U);
                const double T=Step(.0,.85,std::min(X-X0,X1-X));
                // На 2114 изнанка загиба молдинга у кромки крыла
                // упиралась в завальцовку двери ещё в покое. Укорачиваем
                // два внутренних ряда с обоих концов, сохраняя лицевую часть.
                const double ReturnDepth=!Sedan && Part<10 && R.Y<78. ? .5 : 1.9;
                return SamaraBumpers::Vertex(X,S*(R.Y-ReturnDepth*(1.-T)),R.Z,R.F);
            },S<0);
        }
        if (Panel<=0)
        {
            struct Fold {double Y,Z;};
            constexpr Fold Corners[]={{73.,23.5},{77.55,23.4},{79.33,22.9},{80.23,21.96},
                {80.7,20.9},{80.78,19.3},{80.63,18.6},{80.34,18.25},{79.82,18.1},{76.,17.93},{73.,18.1}};
            Grid(Paint,92,int(std::size(Corners))-1,[&](double U,double V)
            {
                const auto Q=Corners[std::lround(V*(std::size(Corners)-1))];
                const double X=std::lerp(-81.1,93.5,U);
                const double T=Step(.0,.071,std::min(U,1.-U));
                return FVertex{{float(X),float(S*(Q.Y-.86*(1.-T))),float(Q.Z+(1.-T)*3.*(1.-V))},
                    {},{float(U),float(V)},{255,255,255,255}};
            },S<0);
        }
    }
    return true;
}
}
