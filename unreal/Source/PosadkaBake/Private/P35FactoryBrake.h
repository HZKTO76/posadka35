// Штатные тормоза экспортированы с кузовом. При сборке шести заводских
// моделей снимаем их с панели 0 до формовки крыльев и деления треугольников.
#pragma once

#include "P35Coachwork.h"
#include "P35WheelTrim.h"
#include <array>
#include <utility>

namespace PosadkaBake::FactoryBrake
{
using Index=std::uint32_t;

// Выработка колодок на диске, кромка с окислами и пружина суппорта.
// Цвет и шероховатость записываем как у металла штатного колеса (MI_1).
inline void Hardware(FRefinedSection& Hub,int Side)
{
    using namespace WheelTrim;
    Builder B{Hub,Side};
    constexpr Finish Lip{0x433427,.58f,.59f},Track{0x616160,.31f,.87f};
    B.Band(12.79,-3.04,12.74,-2.91,32,Lip);
    B.Band(12.74,-2.91,12.32,-2.91,32,Lip);
    B.Band(12.32,-2.91,12.23,-2.96,32,Steel);
    for(double R:{7.76,8.17,9.32,10.54,11.79})
        B.Band(R,-2.95,R-.072,-2.95,48,Track);
    B.Band(7.21,-2.94,6.49,-2.94,32,Steel);
    B.Band(6.49,-2.94,6.09,-2.52,32,Dark);
    B.Band(6.09,-2.52,5.82,-2.52,32,Steel);

    // Оси литья повернуты в плоскости XZ. Левая деталь развёрнута
    // на 180° вокруг Z вместе со шляпками крепежа.
    const double U=std::sin(.86),V=std::cos(.86);
    struct Bend { double T,H,W; };
    constexpr Bend Spring[]={{-3.27,-1.2,.63},{-3.1,-.55,.68},{-1.68,-.55,.72},
        {-1.24,-.26,.49},{1.24,-.26,.49},{1.68,-.55,.72},{3.1,-.55,.68},{3.27,-1.2,.63}};
    for(std::size_t I=1;I<std::size(Spring);++I)
    {
        const auto P=Spring[I-1],Q=Spring[I];
        const double T=Q.T-P.T,H=Q.H-P.H,L=std::hypot(T,H);
        const auto Vertex=[&](Bend A,double W)
        {
            return B.Point(-8.5+U*A.T-V*W,A.H,7.2+V*A.T+U*W,
                           -U*H/L,T/L,-V*H/L,Steel);
        };
        const Index A=Vertex(P,-P.W),C=Vertex(Q,-Q.W),D=Vertex(Q,Q.W),E=Vertex(P,P.W);
        Hub.Indices.insert(Hub.Indices.end(),{A,C,D,A,D,E});
    }
    for(double T:{-2.55,2.55})
    {
        B.X=-8.5+U*T;
        B.Z=7.2+V*T;
        B.Band(.49,-1.1,.49,-.44,12,Dark);
        B.Band(.49,-.44,.41,-.44,12,Steel);
        B.Band(.39,-.47,.39,-.24,6,Steel);
        B.Band(.39,-.24,.31,-.17,6,Alloy);
        B.Band(.31,-.17,.18,-.17,6,Steel);
        B.Band(.18,-.17,0,-.22,6,Dark);
    }
}

// Плоскость ступицы (R58, Y −12 мм) остаётся на своём месте. У штамповки
// есть подштамповка под суппорт, у литого колеса внутрь выходят спицы.
// Увеличиваем глубину колокола ротора, вместе с диском уводим суппорт,
// его пружину и винты. Размеры в см до установки на конкретную машину.
inline void Seat(FRefinedSection& Hub,int Side,bool Steel)
{
    const double Inset=Steel ? .65 : 1.25;
    const double Scale=1.8/(1.8+Inset);
    for (auto& V:Hub.Vertices)
    {
        const double Radius=FactoryRim::Radius(V);
        const bool Face=Radius<5.81 && std::abs(Side*V.Position[1]+1.2)<.001;
        if (!Face) V.Position[1]-=float(Side*Inset);
        // Удлиняется только переход R58 → R60. Нормаль преобразуем
        // обратным масштабом по оси, без изменения сглаживания по окружности.
        if (Radius<6.01 && std::abs(V.Normal[1])>.001 && std::abs(V.Normal[1])<.999)
        {
            const double Y=V.Normal[1]*Scale;
            const double Length=std::hypot(V.Normal[0],Y,V.Normal[2]);
            V.Normal[0]=float(V.Normal[0]/Length);
            V.Normal[1]=float(Y/Length);
            V.Normal[2]=float(V.Normal[2]/Length);
        }
    }
}

// Порядок FL, FR, RL, RR совпадает с runtime/world.json. Колея разная
// на двух осях, поэтому Y находим по плоской крышке каждой ступицы.
// При несовместимой геометрии не публикуем частично разобранный кузов.
inline bool Split(int Model,std::vector<FSection>& Sections,FRefinedSection& Kept,
                  std::array<FRefinedSection,4>& Hubs)
{
    if (Model<1 || Model>=int(std::size(Coachwork::Profiles)) ||
        Sections.size()<2 || Sections[1].Material!=1) return false;
    const auto S=Sections[1];
    const auto& Profile=Coachwork::Profiles[Model];
    constexpr double Z=28.08;
    constexpr Index Caliper=360*3,Housing=288*3,Count=Caliper+Housing;
    if (S.NumVertices<=4*Count || S.NumIndices<=4*Count) return false;
    FRefinedSection Body;
    Body.Vertices.reserve(S.NumVertices-4*Count);
    Body.Indices.reserve(S.NumIndices-4*Count);
    std::array<FRefinedSection,4> Brakes;
    std::array<double,4> Track{};
    std::array<Index,4> Red{};
    std::vector<Index> Remap(S.NumVertices);
    std::vector<std::uint8_t> Target(S.NumVertices,4);
    for(Index I=0;I<S.NumVertices;++I)
    {
        auto V=S.Vertex(I);
        const double X=V.Position[0],Y=V.Position[1],H=V.Position[2]-Z;
        const double Offset=X-(X>0 ? Profile.FrontHub:-Profile.RearHub);
        const double Radius2=Offset*Offset+H*H;
        if (Radius2>=16.*16. || std::abs(Y)<54. || std::abs(Y)>78.)
        {
            Remap[I]=Index(Body.Vertices.size());
            Body.Vertices.push_back(V);
            continue;
        }
        const auto K=std::uint8_t((X<0 ? 2:0)+(Y>0));
        Target[I]=K;
        if (Radius2<.0001 && V.Color[0]==31)
        {
            const double Half=std::abs(Y)+1.2;
            if (Track[K] && std::abs(Track[K]-Half)>.001) return false;
            Track[K]=Half;
        }
        if (V.Color[0]==93 && V.Color[1]==2 && V.Color[2]==3) ++Red[K];
        V.Position[0]=float(Offset);
        V.Position[2]=float(H);
        Remap[I]=Index(Brakes[K].Vertices.size());
        Brakes[K].Vertices.push_back(V);
    }
    for(Index I=0;I<S.NumIndices;I+=3)
    {
        const Index A=S.IndexAt(I),B=S.IndexAt(I+1),C=S.IndexAt(I+2);
        const auto K=Target[A];
        if (K!=Target[B] || K!=Target[C]) return false;
        auto& Indices=K==4 ? Body.Indices : Brakes[K].Indices;
        Indices.insert(Indices.end(),{Remap[A],Remap[B],Remap[C]});
    }
    for(int K=0;K<4;++K)
    {
        auto& Hub=Brakes[K];
        if (Track[K]<65. || Track[K]>76. || Red[K]!=Caliper ||
            Hub.Vertices.size()!=Count || Hub.Indices.size()!=Count) return false;
        const int Side=K%2 ? 1:-1;
        for(auto& V:Hub.Vertices)
        {
            const double Depth=Track[K]-Side*V.Position[1];
            if (Depth<.64 || Depth>6.16) return false;
            V.Position[1]=float(-Side*Depth);
        }
        Hardware(Hub,Side);
        Seat(Hub,Side,Model==1);
    }
    Kept=std::move(Body);
    Hubs=std::move(Brakes);
    Sections[1]=Kept.View(S.Material);
    return true;
}
}
