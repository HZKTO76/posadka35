// Боковая штамповка «Самары». Общие сечения для независимых дверей,
// крыльев, их завальцовки и прикреплённых деталей. Все размеры в см.
#pragma once
#include "P35Sputniki.h"

namespace PosadkaBake::SamaraFlanks
{
using Coachwork::Step;
using Coachwork::V3;

inline double Crease(double X)
{
    return 73.74-.007*X;
}

// Высота нижней грани отбортовки в исходном рельефе. При выправлении
// нельзя поднимать верх арки или сжимать стекло вместе с поясом.
inline double Original(bool Sedan,double X)
{
    constexpr double Stations[]={-208,-197,-186,-175,-169,-161,-155,-150,-143,-138,-130,
        -118,-104,-86,-66,-41,-19,0,23,43,50,59,70,80,87,94,105,116,126,133,140,147,154,162,166,173,180,190,197};
    constexpr double Hatch[]={62.,62.,62.,64.3,65.7,68.,69.9,71.4,72.92,73.48,73.87,
        73.94,73.9,73.84,73.8,73.8,73.79,73.79,73.79,73.8,73.9,74.72,76.2,77.34,77.66,77.24,
        76.14,75.22,74.5,74.3,74.64,75.48,77.14,79.45,80.34,81.26,81.72,80.4,79.};
    constexpr double Saloon[]={59.6,63.46,65.77,67.47,68.3,69.62,70.82,71.96,73.52,74.36,74.96,
        75.08,74.93,75.1,75.4,75.6,75.56,75.25,74.76,74.27,74.2,74.25,74.62,75.34,75.5,75.4,
        74.85,74.25,73.69,73.35,73.38,73.95,75.1,76.97,77.33,77.42,77.32,77.13,76.2};
    static_assert(std::size(Stations)==std::size(Hatch) && std::size(Hatch)==std::size(Saloon));
    return Sputniki::Spline(X,Stations,[&](std::size_t I){return Sedan ? Saloon[I] : Hatch[I];});
}

inline V3 Stamp(bool Sedan,bool Metal,V3 P)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    if (Metal && A>52. && Z<40.)
    {
        const double Nose=Step(154.,162.,X)*(Sedan ? 5.8 : 7.65)*(1.-Step(168.,185.,X));
        const double Tail=Step(144.,152.,-X)*7.45*(1.-Step(157.,169.,-X));
        P.Z+=Step(52.,67.,A)*(Nose+Tail)*(1.-Step(19.,39.,Z));
    }
    if (Metal && X< -68. && X> -163. && Z>28. && Z<84. && A>52.)
    {
        // Свод заднего выреза ниже переднего. Вертикальные участки
        // и нижние концы у порога и брызговика остаются на своих местах.
        const double T=Z-28.08,R=std::hypot(X+117.,T);
        P.Z-=(Sedan ? 3.88 : 2.55)*Step(52.,65.,A)*Step(0.,14.,T)*
             Step(25.,35.,R)*(1.-Step(38.,45.,R))*T/(Sedan ? 37.4 : 36.);
    }
    if (A<68. || X< -189. || X>192. || Z<49. || Z>93.) return P;
    const double Base=Original(Sedan,X);
    const double End=Step(134.,159.,X);
    const double Fade=Step(Sedan ? -188. : -173.,Sedan ? -164. : -151.,X)*
                     (1.-Step(145.,168.,X));
    const double Top=93.-End*(Sedan ? 10.5 : 9.2)-Step(116.,158.,-X)*4.8;
    const double Bottom=std::lerp(64.,50.,std::max(Step(138.,163.,-X),Step(139.,166.,X)));
    const double Raise=Step(Bottom,Base,Z)*(1.-Step(Base,Top,Z));
    P.Z+=(Crease(X)-Base)*Raise*Fade*Step(68.,76.,A);
    return P;
}

// Пороговое расстояние не задаёт отношение эквивалентности для
// std::unique. Сравниваем только с последним оставленным сечением.
template<class Coordinate>
inline void SpaceRows(std::vector<FVertex>& Rows,double Distance,Coordinate At)
{
    std::size_t N=0;
    for (std::size_t I=0;I<Rows.size();++I)
    {
        if (N && std::abs(At(Rows[I])-At(Rows[N-1]))<Distance) continue;
        if (N!=I) Rows[N]=Rows[I];
        ++N;
    }
    Rows.resize(N);
}

// Отбортовка у несъёмного стекла. Берём верхнее ребро эмали с каждого
// борта, чтобы на обеих сторонах стык начинался на самом листе.
inline bool Quarter(FRefinedSection& Skin,int Id,int Side)
{
    const bool Sedan=Id==13;
    std::vector<FVertex> Edge;
    for (const auto& V:Skin.Vertices)
    {
        const auto [X,Y,Z]=Vintage::Point(V);
        if (X< (Sedan ? -143. : -174.) || X> (Id==12 ? -82. : -101.8) ||
            Y*Side<72. || Z<88. || Z>96. || V.Normal[1]*Side<.74 || V.Color[3]!=255) continue;
        const double Row=Sedan ? (X< -110. ? 1. : 2.) : X< -132.76 ? 2. : 3.;
        if (std::abs(V.UV[1]*28.-Row)<.001 && V.UV[0]>.58f && V.UV[0]<.87f)
            Edge.push_back(V);
    }
    std::sort(Edge.begin(),Edge.end(),[](const auto& A,const auto& B){return A.Position[0]<B.Position[0];});
    SpaceRows(Edge,.015,[](const FVertex& V){return V.Position[0];});
    if (Edge.size()<4) return false;
    // Маленький радиус наружной грани, затем полка под стойку.
    Vintage::Grid(Skin,int(Edge.size())-1,5,[&](double U,double V)
    {
        auto P=Edge[std::size_t(std::lround(U*(Edge.size()-1)))];
        const int J=int(std::lround(5.*V));
        constexpr double Run[]={.0,.025,.07,.13,.48,1.},Lift[]={0.,.34,.56,.68,1.08,1.41};
        const double Lip=std::max(3.8,Side*P.Position[1]-69.8);
        P.Position[1]-=float(Side*Run[J]*Lip);
        P.Position[2]+=float(Lift[J]);
        return P;
    },Side>0);
    return true;
}

// Две кромки капота с заходом уплотнителя под передние крылья.
// Продольный ряд в развёртке совпадает на капоте и крыле даже у
// загнутого вниз носка. Уплотнитель движется вместе с капотом.
inline bool Seal(FRefinedSection& Skin,FRefinedSection& Trim,int Side,bool Whole)
{
    std::vector<FVertex> Edge;
    for (auto& V:Skin.Vertices)
    {
        const auto [X,Y,Z]=Vintage::Point(V);
        if (X<80. || Side*Y<62. || Side*Y>73. || Z<73. || Z>98. || V.Color[3]!=255 ||
            std::abs(V.UV[0]-(.5-Side*3./7.))>1.e-5) continue;
        Edge.push_back(V);
        if (!Whole) V.Position[1]-=float(.39*Side);
    }
    std::sort(Edge.begin(),Edge.end(),[](const auto& A,const auto& B){return A.UV[1]>B.UV[1];});
    SpaceRows(Edge,1.e-5,[](const FVertex& V){return V.UV[1];});
    if (Edge.size()<12) return false;
    const auto Count=Edge.size()-1;
    for (std::size_t I=0;I<=Count;++I)
    {
        const V3 T=Vintage::Point(Edge[I+(I<Count)])-Vintage::Point(Edge[I-(I>0)]);
        if (std::hypot(T.X,T.Z)<1.e-6) return false;
    }
    Vintage::Grid(Trim,int(Count),5,[&](double U,double V)
    {
        const auto I=std::size_t(std::lround(U*Count));
        auto P=Edge[I];
        const int J=int(std::lround(5.*V));
        constexpr double Run[]={-.43,-.39,-.275,-.115,0.,.045},Depth[]={-.24,-.034,.016,.006,-.044,-.24};
        const V3 T=Vintage::Point(Edge[I+(I<Count)])-Vintage::Point(Edge[I-(I>0)]);
        const double H=(Depth[J]+(Whole ? .23 : 0.))/std::hypot(T.X,T.Z);
        P.Position[0]-=float(H*T.Z);
        P.Position[1]+=float(Side*Run[J]);
        P.Position[2]+=float(H*T.X-.18*Run[J]);
        Vintage::FinishVertex(P,{0x020303,.58f,.04f});
        return P;
    },Side<0);
    return true;
}

// У тонкой кромки после неравномерной формовки средняя вершина
// иногда пересекает длинную сторону своего треугольника. Возвращаем
// её на видимую сторону с малым запасом. Переносим и копии на швах
// развёртки, сохраняя исходные индексы, жёсткие нормали и подворот.
inline void FairEdge(FRefinedSection& Skin)
{
    const auto& T=Skin.Indices;
    auto At=[&](std::uint32_t I){return Vintage::Point(Skin.Vertices[I]);};
    for (int Pass=0;Pass<6;++Pass)
    {
        bool Changed=false;
        for (std::size_t I=0;I<T.size();I+=3)
        {
            const auto K=T.data()+I;
            const auto P=At(K[0]);
            if (std::abs(P.Y)<73. || P.Z<20. || P.Z>84. || std::abs(P.X)<74. || std::abs(P.X)>180.) continue;
            const auto Face=(At(K[2])-P).Cross(At(K[1])-P);
            V3 N{};
            int Long=0;
            double L=0.;
            for (int J=0;J<3;++J)
            {
                const auto& V=Skin.Vertices[K[J]];
                N.X+=V.Normal[0]; N.Y+=V.Normal[1]; N.Z+=V.Normal[2];
                const auto E=At(K[(J+1)%3])-At(K[J]);
                if (E.Dot(E)>L) {Long=J; L=E.Dot(E);}
            }
            if (Face.Dot(N)>0.) continue;
            const auto A=At(K[Long]),B=At(K[(Long+1)%3]),C=At(K[(Long+2)%3]);
            const auto D=(B-A).Cross(N);
            const double Scale=std::sqrt(D.Dot(D));
            if (Scale<1.e-8) continue;
            const double Move=.015-(C-A).Dot(D)/Scale;
            if (Move>.22) continue;
            const double H=Move/Scale;
            for (auto& V:Skin.Vertices)
            {
                const auto R=Vintage::Point(V)-C;
                if (R.Dot(R)>1.e-8) continue;
                V.Position[0]+=float(H*D.X);
                V.Position[1]+=float(H*D.Y);
                V.Position[2]+=float(H*D.Z);
            }
            Changed=true;
        }
        if (!Changed) break;
    }
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>1 && (Panel<8 || Panel>13)) return true;
    const unsigned Paint=Id==13 ? 21 : 19;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& G=Storage[K];
        if (Parts[K].Material!=Paint && Parts[K].Material!=1) continue;
        for (auto& V:G.Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            if (std::abs(Y)<52. || Z<14. || Z>103. || X< -194. || X>193.) continue;
            // Нижняя кромка уплотнителя пятой двери прячется под стойку.
            if (Id!=13 && Panel<=0 && Parts[K].Material==1 && X< -160. && Z>80. && Z<103. &&
                V.Color[0]==3 && Coachwork::FrontTrim::Match(V,.35,0.))
            {
                const double Shift=.42*Step(160.,170.,-X)*Step(80.,87.,Z)*(1.-Step(92.,103.,Z));
                V.Position[1]-=float(std::copysign(Shift,Y));
                continue;
            }
            if (Parts[K].Material==1 && (X< -122. || X>118. || Z<60. || std::abs(Y)<67.)) continue;
            if (Parts[K].Material==Paint && !V.Color[3] && V.Color[0]!=3) continue;
            if (!Vintage::Transform(V,[&](V3 P){return Stamp(Id==13,Parts[K].Material==Paint,P);})) return false;
            if (Parts[K].Material!=Paint || Z<56. || Z>85. || std::abs(Y)<72.) continue;
            // До торца штамповка сходит на нет. У исходного ребра
            // есть отдельные нормали для трёхмиллиметровой фаски.
            const double End=std::max(Step(136.,147.,X),Step(Id==13 ? 161. : 147.,Id==13 ? 180. : 167.,-X));
            if (End>0. && V.UV[1]>=.28f && V.UV[1]<=.49f && V.Normal[1]*Y>29. && V.UV[0]<.94f)
            {
                const double Sign=Y<0. ? -1. : 1.;
                const double XN=X>0. ? .047 : -.037;
                const double ZN=Z>77. ? .12 : .046;
                const V3 N{std::lerp(double(V.Normal[0]),XN,End),
                    std::lerp(double(V.Normal[1]),Sign,End),std::lerp(double(V.Normal[2]),ZN,End)};
                const double L=std::sqrt(N.Dot(N));
                V.Normal[0]=float(N.X/L); V.Normal[1]=float(N.Y/L); V.Normal[2]=float(N.Z/L);
            }
        }
        if (Parts[K].Material==Paint) FairEdge(G);
        Parts[K]=G.View(Parts[K].Material);
    }
    if (Panel<=1)
    {
        const auto Find=[&](unsigned Mat)
        {
            return std::size_t(std::find_if(Parts.begin(),Parts.end(),[&](const auto& P)
                {return P.Material==Mat;})-Parts.begin());
        };
        const auto A=Find(Paint),B=Find(1);
        if (A>=Storage.size() || B>=Storage.size()) return false;
        if (Panel<=0)
        {
            // Старая плоская полка за стеклом проходила через крыло.
            Vintage::Remove(Storage[B],[](const auto& V)
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                return X< -77. && Z>85. && std::abs(Y)>65. &&
                    Coachwork::FrontTrim::Match(V,.50,0.) && V.Color[0]==4;
            });
        }
        for (int Side:{-1,1})
        {
            if (Panel<=0 && !Quarter(Storage[A],Id,Side)) return false;
            if (Panel!=0 && !Seal(Storage[A],Storage[B],Side,Panel<0)) return false;
        }
        Parts[A]=Storage[A].View(Paint);
        Parts[B]=Storage[B].View(1);
    }
    return true;
}
}
