// Окантовка под прозрачным колпаком и фрезеровка внутренней стороны
// рассеивателя. Координаты в см. У лампы остаются исходные MI_3 и MI_4.
#pragma once
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaLineup.h"
#include <array>
#include <map>

namespace PosadkaBake::OpticsDetail
{
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using Vintage::Point;
constexpr Finish Seal{0x050606,.51f,.02f},Steel{0x454d51,.25f,.68f},
    Plate{0xb9c4c7,.18f,.87f},Edge{0xe1e4de,.15f,.79f},
    Garnet{0x630409,.22f,.09f},Scarlet{0xcf1211,.17f,.19f};

// В локальных координатах X направлен наружу, Y к крылу. Левый
// и правый колпаки получают идентичное сечение и обратный обход.
struct Surface
{
    int Front,Side;
    struct Face { V3 A,B,C; double Denom; };
    std::vector<Face> Faces;
    V3 Local(V3 P) const { return {P.X*Front,P.Y*Side,P.Z}; }
    bool Has(V3 P) const { return P.X*Front>128. && P.Y*Side>18. && P.Z>20.; }

    Surface(int F,int S,const FRefinedSection& Glass): Front(F),Side(S)
    {
        const auto At=[&](std::size_t I){return Local(Point(Glass.Vertices[Glass.Indices[I]]));};
        for (std::size_t I=0;I<Glass.Indices.size();I+=3)
        {
            if (!Has(Point(Glass.Vertices[Glass.Indices[I]]))) continue;
            const auto A=At(I),B=At(I+1)-A,C=At(I+2)-A;
            const double D=B.Y*C.Z-B.Z*C.Y;
            if (std::abs(D)>1.e-10) Faces.push_back({A,B,C,1./D});
        }
    }

    // Берём глубину с треугольника MI_5, уже изогнутого вместе с крылом.
    double Depth(double Y,double Z) const
    {
        double X=0.;
        for (const auto& [A,B,C,D]:Faces)
        {
            const double U=((Y-A.Y)*C.Z-(Z-A.Z)*C.Y)*D;
            if (U< -1.e-6 || U>1.000001) continue;
            const double V=((Z-A.Z)*B.Y-(Y-A.Y)*B.Z)*D;
            if (V>=-1.e-6 && U+V<=1.000001) X=std::max(X,A.X+B.X*U+C.X*V);
        }
        return X;
    }

    FVertex At(double Y,double Z,double D,Finish F) const
    {
        const auto P=Local({Depth(Y,Z)-D,Y,Z});
        FVertex V{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
        Vintage::FinishVertex(V,F);
        return V;
    }
};

// Раздельные стороны полированной фаски. Направление обхода UE
// противоположно нормали. Вдоль коротких закруглений не растягиваем
// треугольник через вершину следующего ребра.
inline void Strip(FRefinedSection& M,const FVertex& A,const FVertex& B,
                  const FVertex& C,const FVertex& D,int Front)
{
    const auto N=(Point(C)-Point(A)).Cross(Point(B)-Point(A));
    const auto K=(Point(C)-Point(B)).Cross(Point(D)-Point(B));
    if (N.X*K.X<=1.e-13 || N.Dot(K)<=0.) return;
    const bool Reverse=N.X*Front<0.;
    const auto First=std::uint32_t(M.Vertices.size());
    for (auto V:{A,B,C,D})
    {
        const auto T=V3{N.X+K.X,N.Y+K.Y,N.Z+K.Z};
        const double L=std::sqrt(T.Dot(T))*(Reverse ? -1. : 1.);
        V.Normal[0]=float(T.X/L);
        V.Normal[1]=float(T.Y/L);
        V.Normal[2]=float(T.Z/L);
        M.Vertices.push_back(V);
    }
    const auto J=First+1,U=First+2,V=First+3;
    if (Reverse) M.Indices.insert(M.Indices.end(),{First,U,J,J,U,V});
    else M.Indices.insert(M.Indices.end(),{First,J,U,J,V,U});
}

// Внешнее ребро рассеивателя принадлежит одному треугольнику.
// Шов UV на круглой фаре свариваем только на время поиска контура.
inline void Beads(FRefinedSection& Trim,const FRefinedSection& Glass,const Surface& S)
{
    using Key=std::array<long,3>;
    struct Node
    {
        V3 P{},Inset{};
        double Length=1.;
        int Degree=0;
    };
    struct Link { unsigned Uses=0; V3 Third{}; };
    std::map<Key,Node> Nodes;
    std::map<std::pair<Key,Key>,Link> Links;
    for (std::size_t I=0;I<Glass.Indices.size();I+=3)
    {
        if (!S.Has(Point(Glass.Vertices[Glass.Indices[I]]))) continue;
        Key K[3];
        for (unsigned J=0;J<3;++J)
        {
            const auto P=S.Local(Point(Glass.Vertices[Glass.Indices[I+J]]));
            K[J]={std::lround(P.X*1000.),std::lround(P.Y*1000.),std::lround(P.Z*1000.)};
            Nodes[K[J]].P=P;
        }
        for (unsigned J=0;J<3;++J)
        {
            auto& LinkData=Links[std::minmax(K[J],K[(J+1)%3])];
            LinkData.Third=Nodes[K[(J+2)%3]].P;
            ++LinkData.Uses;
        }
    }
    for (const auto& [Pair,E]:Links) if (E.Uses==1)
    {
        auto& A=Nodes[Pair.first];
        auto& B=Nodes[Pair.second];
        const auto T=B.P-A.P,U=E.Third-A.P;
        const double L=std::hypot(T.Y,T.Z);
        if (L<.015) continue; // малое центральное отверстие полярной сетки
        const double Sign=T.Y*U.Z>T.Z*U.Y ? 1. : -1.;
        for (Node* P:{&A,&B})
        {
            P->Inset.Y-=Sign*T.Z/L;
            P->Inset.Z+=Sign*T.Y/L;
            P->Length=std::min(P->Length,L);
            ++P->Degree;
        }
    }
    // Наружный бутил, отражающая грань и загнутый внутрь бортик.
    // На заднем фонаре за кромкой виден дымчатый пластик.
    std::map<Key,std::array<FVertex,4>> Rows;
    for (const auto& [K,N]:Nodes) if (N.Degree==2)
    {
        const auto T=N.Inset;
        const double L=std::hypot(T.Y,T.Z);
        if (L<.6) continue;
        constexpr double Span[]={.018,.14,.225,.31},D[]={.194,.085,.068,.225};
        const double Scale=std::min({1.,N.Length*2.,.58*L})/L;
        const Finish FinishAt[]={Seal,S.Front>0 ? Steel : Seal,S.Front>0 ? Edge : Steel,Seal};
        auto& Row=Rows[K];
        for (unsigned J=0;J<4;++J)
        {
            const double W=Span[J]*Scale;
            Row[J]=S.At(N.P.Y+T.Y*W,N.P.Z+T.Z*W,D[J],FinishAt[J]);
            if (std::abs(Row[J].Position[0])<120.f) { Rows.erase(K); break; }
        }
    }
    for (const auto& [Pair,E]:Links) if (E.Uses==1)
    {
        const auto A=Rows.find(Pair.first),B=Rows.find(Pair.second);
        if (A==Rows.end() || B==Rows.end()) continue;
        for (int J=0;J<3;++J)
            Strip(Trim,A->second[J],B->second[J],A->second[J+1],B->second[J+1],S.Front);
    }
}

struct Site { double Y,Z,Radius; };
// Центры красной секции на конкретных кузовах, а не габарит всего
// блока с белой вставкой и поворотником. Радиус ограничен её высотой.
inline constexpr Site Stop[]={
    {61,83,3.2},{45,72,3.1},{58,65,3.2},{62,70,2.96},{61,83,3.9},{68,86.6,2.62},
    {58,69,2.35},{68,67,3.3},{54,78,2.8},{63,89,3.1},{45,77,2.7},{66,77,2.7},
    {58,65,3.2},{60,65,2.52},{68,61,3.3},{57,67,3.9},{68,61,3.3},{63,89,3.1},
    {63,89,3.1},{58,66,2.35},{59,83,4.3},{55,75,1.95},{63,76,4.1},{69,77,1.55}
};
static_assert(std::size(Stop)==PosadkaLineup::Count);

// В старой фаре экран нити оставляет открытой широкую чашу. На
// фарах с уже смоделированным цоколем второй экран не ставим.
inline void Insert(FRefinedSection& Trim,const Surface& S,Site P,bool Ruby)
{
    constexpr unsigned Steps=40;
    std::array<std::array<FVertex,3>,Steps> Rows;
    const int Count=Ruby ? 3 : 1;
    for (int K=0;K<Count;++K)
    {
        const double Radius=P.Radius*(Ruby ? .47+.255*K : 1.);
        const double Width=Ruby ? .049 : .16;
        for (unsigned I=0;I<Steps;++I)
        {
            const double A=I*(2.*std::numbers::pi/Steps);
            for (int J=0;J<3;++J)
            {
                const double R=Radius+Width*(J-1);
                const double D=Ruby ? (J==1 ? .052 : .099) : (J==1 ? .32 : J ? .51 : .64);
                const Finish F=Ruby ? (J==1 ? Scarlet : Garnet) : J==1 ? Edge : J ? Steel : Plate;
                auto& V=Rows[I][J];
                V=S.At(P.Y+std::cos(A)*R,P.Z+std::sin(A)*R,D,F);
                if (std::abs(V.Position[0])<120.f) return;
            }
        }
        for (unsigned I=0;I<Steps;++I)
        {
            const auto& A=Rows[I];
            const auto& B=Rows[(I+1)%Steps];
            for (int J=0;J<2;++J) Strip(Trim,A[J],B[J],A[J+1],B[J+1],S.Front);
        }
    }
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    if (Panel< -1) return true;
    auto Trim=Parts.size(),Glass=Trim;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material==1) Trim=K;
        if (Parts[K].Material==5) Glass=K;
    }
    if (Glass==Parts.size() || Trim==Parts.size()) return true;
    auto& M=Storage[Trim];
    const auto& Lens=Storage[Glass];
    for (int F:{-1,1}) for (int Sign:{-1,1})
    {
        if (F>0 && PosadkaLineup::TenFamily(Id)) continue; // в TenFront и PrioraFront
        const Surface S(F,Sign,Lens);
        if (S.Faces.empty()) continue;
        Beads(M,Lens,S);
        if (F<0) Insert(M,S,Stop[Id],true);
        else if (Id==0 || Id==10 || Id==11) Insert(M,S,{50.85,66.95,1.73},false);
        else if (PosadkaLineup::Offroad(Id)) Insert(M,S,{57.2,79.9,1.84},false);
        else if (Id==PosadkaLineup::Tico) Insert(M,S,{44.5,62.5,1.45},false);
    }
    Parts[Trim]=M.View(1);
    return true;
}
}
