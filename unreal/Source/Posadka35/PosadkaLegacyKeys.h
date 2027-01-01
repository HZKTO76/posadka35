// №93. Общая Читырка. Щит в сантиметрах площадки, ключи в осях двух штифтов.
// Сборка лицом в −X, после установки на стену в −Y. Вправо в кадре идёт −X.
#pragma once
#include "PosadkaBoxKey.h"
#include "PosadkaDawnParcel.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaLegacy::Keys
{
using PosadkaStory::Handset::Mesh;
inline constexpr PosadkaFirst::Point Pivot(bool Second)
{
    return {Second ? 506.:534.,232.,151.};
}

// Щеколда даёт обоим кольцам один толчок поперёк стены. Приведённая
// длина маятника в см зависит от корпуса пульта и вылета лезвия.
// Решение по времени плана, без интегрирования по кадрам. Результат в ° UE.
inline double Angle(double T,bool Second)
{
    if (!(T>.18 && T<6.)) return 0.;
    const double L=Second ? 6.48:7.57,Loss=Second ? 1.02:.87;
    const double W=std::sqrt(981./L-Loss*Loss),S=T-.18;
    const double Stop=std::min(1.,(6.-T)/.55);
    return (180./std::numbers::pi)*20./(L*W)*std::exp(-Loss*S)*std::sin(W*S)*Stop*Stop*(3.-2.*Stop);
}

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Point Centre{520.,235.,151.};
constexpr Finish Body{0x0d2728,.43f,.19f},Fold{0x213934,.52f,.17f},Face{0x88917a,.59f,.075f},
    Shadow{0x091312,.64f,.12f},Bright{0xbdb59e,.22f,.85f},Zinc{0x828577,.39f,.72f},
    Bare{0x777061,.51f,.59f},Pitted{0x533221,.78f,.23f},Stain{0x656651,.77f,.085f},
    Primer{0x3e493e,.7f,.18f},Chip{0xa0a38e,.54f,.12f},Cream{0xe5d5a9,.34f,.018f},
    Name{0x030b0f,.33f,.047f},Stencil{0xfbe6ba,.38f,.016f},
    Tangerine{0xe24507,.34f,.035f},Azure{0x07557c,.32f,.09f},
    Pad{0x131414,.67f,.017f},Grip{0x090a09,.52f,.012f},Case{0x0b1017,.38f,.041f},
    Rim{0x282b29,.33f,.25f},Alloy{0x77572c,.29f,.79f},Lens{0x8f0301,.145f,.012f};

// Прессованные штрихи. У букв есть лицевая грань и стенки по контуру.
// Диагонали полосок и стыки соседних сегментов остаются внутри.
inline void Raised(Mesh& M,Point At,std::u32string_view Word,double Height,Finish Paint)
{
    Mesh Front;
    for (std::size_t I=0;I<Word.size();++I)
    {
        const Point P{0.,(double(I)-.5*(Word.size()-1))*.959*Height,0.};
        const Pen Nib{Front,P};
        const auto A=Front.Vertices.size();
        if (Word[I]==U'Ц' || Word[I]==U'Щ')
        {
            Nib.Line(.136,Paint,{{-.34,.54},{-.34,-.45},{.36,-.45},{.36,-.65}});
            Nib.Line(.136,Paint,{{.26,-.45},{.26,.54}});
            if (Word[I]==U'Щ') Nib.Line(.136,Paint,{{-.04,-.45},{-.04,.54}});
        }
        else if (Word[I]==U'И')
        {
            for (double U:{-.304,.304}) Nib.Line(.136,Paint,{{U,-.557},{U,.557}});
            Nib.Line(.131,Paint,{{-.306,-.493},{.306,.493}});
        }
        else if (Word[I]==U'/') Nib.Line(.125,Tangerine,{{-.243,-.59},{.243,.59}});
        else
        {
            PosadkaDawn::Parcel::Bench::Print(Front,P,Word.substr(I,1),Height,Paint,false);
            continue;
        }
        for (auto J=A;J<Front.Vertices.size();++J)
        {
            auto* V=Front.Vertices[J].Position;
            V[1]=float(P.Y+(V[1]-P.Y)*Height);
            V[2]*=float(Height);
        }
    }
    const auto Base=Mesh::Index(M.Vertices.size());
    const auto Top=[&](Mesh::Index I)
    {
        const auto& V=Front.Vertices[I].Position;
        return Point{At.X-.108,At.Y+V[1],At.Z+V[2]};
    };
    for (Mesh::Index I=0;I<Front.Vertices.size();++I)
    {
        auto V=Front.Vertices[I];
        const auto P=Top(I);
        V.Position[0]=float(P.X); V.Position[1]=float(P.Y); V.Position[2]=float(P.Z);
        M.Vertices.push_back(V);
    }
    for (auto I:Front.Indices) M.Indices.push_back(Base+I);
    // Pen::Line записывает пары треугольников (a,c,b), (b,c,d).
    for (std::size_t K=0;K<Front.Indices.size();K+=6)
    {
        const auto* T=Front.Indices.data()+K;
        const auto Wall=[&](Mesh::Index A,Mesh::Index B)
        {
            const auto P=Top(A),Q=Top(B);
            const auto N=Unit({0.,Q.Z-P.Z,P.Y-Q.Y});
            const auto J=Mesh::Index(M.Vertices.size());
            const Finish Edge=Paint==Name ? Shadow:Zinc;
            for (auto V:{Point{At.X,P.Y,P.Z},Point{At.X,Q.Y,Q.Z},Q,P}) M.Add(V,N,Edge);
            M.Indices.insert(M.Indices.end(),{J,J+1,J+2,J,J+2,J+3});
        };
        Wall(T[0],T[1]); Wall(T[5],T[2]);
        if (!K || T[-2]!=T[0]) Wall(T[2],T[0]);
        if (K+6==Front.Indices.size() || T[6]!=T[1]) Wall(T[1],T[5]);
    }
}

inline void Screw(Mesh& M,Point At,double R,double Phase)
{
    // Завальцованная шайба, купол с потёртым краем и два шлица.
    M.Part(At,Axis::Face,0.,0.,8,{
        {0.,R,-90.,Shadow},{.12*R,R,0.,Zinc},{.17*R,.94*R,90.,Bare},
        {.17*R,.71*R,90.,Shadow},{.22*R,.69*R,0.,Steel},{.32*R,.67*R,25.,Zinc},
        {.45*R,.52*R,63.,Bright},{.48*R,.42*R,90.,Zinc}});
    for (double T:{Phase,Phase+Pi*.5})
    {
        const double X=.395*R*std::cos(T),Y=.395*R*std::sin(T);
        Pen{M,Plus(At,{-.49*R,0.,0.})}.Line(.144*R,Felt,{{-X,-Y},{X,Y}});
    }
}

// Точёный штифт. Два витка проволоки проходят между буртиками
// на шейке радиусом 3,2 мм. Ось проходит через центр шейки.
inline void Pin(Mesh& M,double Y)
{
    M.Part({0.,Y,0.},Axis::Face,0.,0.,12,{
        {0.,1.32,-90.,Shadow},{.08,1.36,0.,Rubber},{.16,1.29,61.,Trim},
        {.22,1.16,76.,Zinc},{.23,.78,90.,Steel},{.29,.64,32.,Bright},
        {.39,.59,11.,Steel},{.47,.48,63.,Zinc},{.65,.421,4.,Trim},
        {2.54,.421,0.,Steel},{2.64,.397,34.,Bright},{2.72,.32,5.,Zinc},
        {3.28,.32,0.,Bright},{3.33,.49,-55.,Steel},{3.4,.58,-23.,Zinc},
        {3.56,.59,4.,Bright},{3.65,.54,48.,Zinc},{3.69,.45,76.,Bright},
        {3.70,.38,90.,Steel},{3.68,.33,119.,Trim},{3.68,.30,90.,Zinc}});
}

// Сколы расходятся от крепежа. На щите под каждым ключом остаются
// отдельные дуги от лезвия и короткие затёртые следы от корпуса.
inline void Scars(Mesh& M,double Y,bool Second)
{
    Noise R{Second ? 932u:931u};
    for (int I=0;I<91;++I)
    {
        const double Radius=I<38 ? 1.15+.68*R.Next():
            (I<58 ? 6.:12.)+1.17*R.Next()-(Second ? 1.:0.);
        const double A=(R.Next()-.5)*(I<38 ? 6.28:.79);
        const double W=(.09+.73*R.Next())/Radius;
        const auto At=[&](double T,double D)
        {
            return std::array<double,2>{D*std::sin(T),-D*std::cos(T)};
        };
        Pen{M,{-.008-.001*(I%6),Y,0.}}.Line(.019+.054*R.Next(),I%9==0 ? Pitted:
            I%5==0 ? Bare:I%3==0 ? Chip:Stain,{At(A,Radius),At(A+W*.61,Radius+.019),At(A+W,Radius)});
    }
}

inline void Nameplate(Mesh& M,double Y,bool Second)
{
    // Сменная табличка в латунной обойме, цвет канта совпадает с пультом.
    M.Part({0.,Y,6.32},Axis::Face,11.22,2.19,8,{
        {0.,1.02,-90.,Shadow},{.12,1.05,0.,Trim},{.34,1.05,0.,Alloy},
        {.44,.99,53.,Bright},{.46,.85,90.,Brass},{.46,.77,90.,Alloy},
        {.39,.71,150.,Dull},{.38,.64,95.,Shadow},{.40,.57,90.,Cream}});
    for (double S:{-1.,1.})
    {
        Screw(M,{-.40,Y+S*10.51,6.32},.48,1.65*Y+S);
        Plaque(M,{-.40,Y+S*9.14,6.32},.27,4.25,.06,.125,Second ? Azure:Tangerine);
    }
    Raised(M,{-.40,Y,6.23},Second ? U"УТЮГ":U"ЦАРЁВ",3.38,Name);
}

inline void PanelWork(Mesh& M)
{
    // Корпус загнут назад до стены. Внутри завальцовки выбит светлый
    // щит, по бокам — два продольных ребра жёсткости.
    M.Part({},Axis::Face,33.,18.5,10,{
        {-4.,3.6,-90.,Shadow},{-3.93,3.84,-48.,Trim},{-3.57,4.,0.,Body},
        {-.52,4.,0.,Body},{-.15,3.93,26.,Fold},{.19,3.71,46.,Fold},
        {.36,3.38,73.,Body},{.39,3.05,90.,Body},{.38,2.82,98.,Fold},
        {.31,2.69,134.,Bare},{.31,2.59,90.,Zinc},{.34,2.42,76.,Body},
        {.34,1.3,90.,Body},{.24,1.02,129.,Fold},{.095,.87,146.,Shadow},
        {.017,.71,117.,Primer},{0.,.47,90.,Face}});
    Noise N{9345};
    for (double S:{-1.,1.})
    {
        for (double D:{-1.,1.})
        {
            Screw(M,{0.,31.71*S,17.23*D},.91,N.Next()*Pi);
            const Pen Wear{M,{-.015,31.71*S,17.23*D}};
            for (int I=0;I<19;++I)
            {
                const double A=N.Next()*Pi*2.,U=.87+.32*N.Next();
                const double Y=U*std::cos(A),Z=U*std::sin(A),L=N.Next()*(D>0. ? .89:.35);
                Wear.Line(.037+.11*N.Next(),I%5 ? Stain:Pitted,{{Y,Z},{Y+.03,Z-L}});
            }
        }
        for (int I=0;I<2;++I)
        {
            const double Y=S*(29.7+1.46*I);
            M.Part({0.,Y,-1.45},Axis::Face,0.,12.66,8,{
                {-.043,.59,-90.,Stain},{-.021,.63,0.,Stain},{.01,.611,75.,Stain},
                {.069,.49,53.,Stain},{.19,.38,44.,Face},
                {.25,.26,75.,Chip},{.26,.09,90.,Face}});
        }
        for (int I=0;I<68;++I)
        {
            const double Y=(N.Next()-.5)*63.,Z=S*(20.02+.68*N.Next());
            Pen{M,{-.359,Y,Z}}.Line(.028+.095*N.Next(),I%6 ? Fold:Bare,
                {{0.,0.},{.23,.061},{.25+N.Next()*.93,.084}});
        }
    }
    // Эмалированная строка над обеими ячейками.
    Shell(M,{0.,0.,14.28},Axis::Face,54.4,7.04,.25,.89,Trim,8,.087);
    Shell(M,{-.25,0.,14.28},Axis::Face,53.96,6.6,.21,.72,Body,8,.071);
    Raised(M,{-.46,0.,14.36},U"ОБЩАК / ЧИТЫРКА",3.21,Stencil);
    for (double S:{-1.,1.}) Screw(M,{-.46,S*24.71,14.28},.58,1.7*S);
    for (bool Second:{false,true})
    {
        const double Y=Centre.X-Pivot(Second).X;
        Nameplate(M,Y,Second);
        Scars(M,Y,Second);
        Pin(M,Y);
    }
    // Нижний лоток с закатанным краем и отгибами по торцам.
    Shell(M,{-1.98,0.,-17.61},Axis::Top,54.,4.02,.28,.75,Body,8,.081);
    Shell(M,{-3.68,0.,-17.51},Axis::Top,53.35,.39,1.56,.19,Fold,6,.075);
    Tube(M,Zinc,.174,16,0.,{{-3.68,-26.52,-15.98},{-3.68,26.52,-15.98}});
    for (double S:{-1.,1.})
        Shell(M,{-1.91,S*26.5,-17.51},Axis::Top,.34,3.83,1.56,.17,Fold,6,.055);
    for (int I=0;I<99;++I)
    {
        const double Y=(N.Next()-.5)*50.,Z=-16.9+N.Next()*.75;
        Pen{M,{-3.89,Y,Z}}.Line(.037+.094*N.Next(),I%3 ? Body:Bare,
            {{0.,0.},{.21,.03},{.24+N.Next()*.48,.06}});
    }
}

// Одинаковая нарезка на обоих экземплярах от одной машины.
// Заготовка из «Первого ряда» ориентирована остриём вдоль +Y.
// Здесь разворачиваем остриё в −Z, дорожку фрезы к зрителю.
inline void Down(Mesh& M,std::size_t Begin,double DZ)
{
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const auto X=P[0],Y=P[1];
            P[0]=-P[2]; P[1]=X; P[2]=-Y;
        }
        V.Position[2]+=float(DZ);
    }
}

inline void RemoteButton(Mesh& M,double Z,double Width,bool Open)
{
    // Эластичная мембрана и полированная от пальцев площадка.
    M.Part({0.,0.,Z},Axis::Face,Width*.5-.49,.037,8,{
        {.644,.49,-90.,Felt},{.684,.49,0.,Felt},{.699,.457,73.,Rim},
        {.691,.411,96.,Felt},{.73,.388,0.,Grip},{.79,.367,44.,Pad},
        {.818,.298,77.,Rim},{.82,.19,90.,Pad}});
    Plaque(M,{-.82,0.,Z-.097},.453,.314,.024,.055,Cream,4);
    const Pen Icon{M,{-.831,0.,Z}};
    if (Open) Icon.Line(.066,Cream,{{-.146,.036},{-.146,.17},{-.097,.257},{0.,.29},
        {.12,.263},{.176,.182},{.176,.15}});
    else Icon.Line(.066,Cream,{{-.146,.036},{-.146,.17},{-.097,.257},{0.,.29},
        {.097,.257},{.146,.17},{.146,.036}});
    Disk(M,{-.844,0.,Z-.093},.064,.014,Grip,5);
}

inline void Fob(Mesh& M,bool Second)
{
    const double U=Second ? .15:.37,V=Second ? .92:1.31;
    constexpr double R=1.40,Start=-2.46;
    const double Mid=Start-V-R,End=Mid-V-R;
    const auto Accent=Second ? Azure:Tangerine;
    // Скоба охватывает оба витка кольца. Низ перекладины лежит
    // на верхней образующей нижней проволоки кольца.
    Tube(M,Bright,.082,16,.225,{{-.39,0.,-2.72},{-.39,0.,-1.836},{.39,0.,-1.836},{.39,0.,-2.72}});
    Shell(M,{0.,0.,Start-.27},Axis::Top,.73,1.07,.39,.29,Rim,7,.1);
    // Сопряжение полуформ. В углублении между ними — торец прокладки.
    M.Part({0.,0.,Mid},Axis::Face,U,V,11,{
        {-.616,.80,-90.,Grip},{-.61,1.01,-87.,Grip},{-.574,1.17,-68.,Case},
        {-.49,1.29,-48.,Rim},{-.378,1.36,-20.,Case},{-.221,R,0.,Grip},
        {-.092,R,0.,Case},{-.051,1.38,54.,Rim},{-.044,1.34,73.,Felt},
        {.048,1.34,0.,Rubber},{.065,1.389,-43.,Grip},{.117,R,0.,Case},
        {.295,R,0.,Second ? Rim:Alloy},{.354,1.377,31.,Bright},
        {.481,1.298,44.,Second ? Trim:Brass},{.526,1.201,62.,Case},
        {.588,1.076,77.,Grip},{.611,1.02,90.,Rim},{.597,.994,151.,Felt},
        {.591,.955,90.,Felt},{.625,.9,55.,Case},{.65,.72,90.,Grip}});
    // Крышка батареи и два глубоко посаженных винта на обороте.
    Shell(M,{.615,0.,Mid},Axis::Back,1.84,2.1,.058,.71,Felt,8,.016);
    Shell(M,{.673,0.,Mid},Axis::Back,1.75,2.01,.04,.68,Grip,8,.014);
    for (double S:{-1.,1.})
    {
        const auto Bolt=M.Vertices.size();
        Screw(M,{},.238,S*1.3);
        Yaw(M,Bolt,{.616,0.,Mid+S*(V+.27)},180.);
    }
    if (Second)
    {
        RemoteButton(M,Mid+.68,1.94,false);
        RemoteButton(M,Mid-.46,1.94,true);
        Plaque(M,{-.65,0.,Mid-1.36},1.19,.37,.091,.182,Accent,7);
    }
    else
    {
        RemoteButton(M,Mid+1.,2.05,false);
        RemoteButton(M,Mid-.16,2.05,true);
        Plaque(M,{-.65,0.,Mid-1.31},1.81,.77,.124,.37,Accent,8);
        const Pen Alarm{M,{-.785,0.,Mid-1.31}};
        Alarm.Line(.055,Cream,{{.047,-.166},{-.253,-.166},{0.,.227},{.253,-.166},{-.047,-.166}});
        for (double S:{-1.,1.})
            for (int I=-3;I<=3;++I)
                Plaque(M,{-.575,S*1.237,Mid+I*.324},.183,.099,.108,.046,Pad,4);
    }
    const auto Dot=Point{-.645,0.,Mid+V+.543};
    M.Part(Dot,Axis::Face,0.,0.,8,{
        {0.,.14,-90.,Felt},{.014,.159,0.,Felt},{.038,.147,69.,Rim},{.042,.115,90.,Felt},
        {.068,.094,62.,Lens},{.081,.057,82.,Lens},{.082,.031,90.,Record}});
    // Обойма удерживает хвостовик между половинками пульта.
    Shell(M,{0.,0.,End+.219},Axis::Bottom,1.71,.84,.46,.264,Grip,7,.088);
    Shell(M,{0.,0.,End-.23},Axis::Bottom,1.43,.61,.17,.176,Zinc,7,.046);
    const auto A=M.Vertices.size();
    PosadkaFirst::BoxKey::Detail::Blade(M);
    Down(M,A,End+.066);
}
}

inline Mesh Board()
{
    Mesh M;
    Detail::PanelWork(M);
    Detail::Yaw(M,0,Detail::Centre,90.);
    return M;
}

inline Mesh Key(bool Second)
{
    Mesh M;
    PosadkaFirst::BoxKey::Detail::SplitRing(M);
    // Внутренний радиус 1,12 см минус радиус штифта.
    Detail::Down(M,0,PosadkaFirst::BoxKey::RingY-.798);
    Detail::Fob(M,Second);
    Detail::Yaw(M,0,{},90.);
    return M;
}
}
