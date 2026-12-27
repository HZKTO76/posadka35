// Адаптивная сетка кузова для деформации. Вход — проверенные Parse секции
// в сантиметрах UE после SplitSteering. Исходный P35M остаётся пригоден для потока.
#pragma once

#include "P35Mesh.h"
#include <algorithm>
#include <unordered_map>

namespace PosadkaBake
{
struct FRefinedSection
{
    std::vector<FVertex> Vertices;
    std::vector<std::uint32_t> Indices;

    FSection View(std::uint32_t Material) const
    {
        return {Material,std::uint32_t(Vertices.size()),std::uint32_t(Indices.size()),
                reinterpret_cast<const std::uint8_t*>(Vertices.data()),
                reinterpret_cast<const std::uint8_t*>(Indices.data())};
    }
};

namespace Refinement
{
inline constexpr double LimitCM=13.;

// Сетка вокруг вальцовки. Участок с резкой сменой кривизны уже
// обычного шага в 6 см. Предел зависит только от середины ребра,
// поэтому и соседняя панель, и подворот получат тот же набор точек.
struct WheelArches
{
    double Front=0,Rear=0;
    double Limit(const float* A,const float* B,double Ordinary) const
    {
        const double Y=std::abs(.5*(double(A[1])+B[1]));
        const double Z=.5*(double(A[2])+B[2]);
        if (Y<=58. || Z>90. || Z<10.) return Ordinary;
        const double X=.5*(double(A[0])+B[0]);
        const double DX=X>0 ? X-Front : X+Rear;
        if (std::abs(DX)>65.) return Ordinary;
        const double R=std::sqrt(DX*DX+(Z-28.1)*(Z-28.1));
        const double Away=std::max({0.,std::abs(R-39.)-5.,72.-Y,20.-Z});
        return std::min(Ordinary,1.55+.33*Away);
    }
};

inline FVertex Middle(const FVertex& A,const FVertex& B)
{
    // Как в tools/unreal/refine.mjs, перед нормализацией округляем до float.
    const auto Half=[](float X,float Y){ return float((double(X)+Y)*.5); };
    FVertex V{};
    for (int K=0;K<3;++K)
    {
        V.Position[K]=Half(A.Position[K],B.Position[K]);
        V.Normal[K]=Half(A.Normal[K],B.Normal[K]);
        V.Color[K]=std::uint8_t((A.Color[K]+B.Color[K]+1)/2);
    }
    for (int K=0;K<2;++K) V.UV[K]=Half(A.UV[K],B.UV[K]);
    const double Length=std::hypot(double(V.Normal[0]),double(V.Normal[1]),double(V.Normal[2]));
    for (int K=0;K<3;++K) V.Normal[K]=Length>1.e-6 ? float(V.Normal[K]/Length) : A.Normal[K];
    // Альфа — маска окраски, не прозрачность. Не размываем её на границе вставки.
    const bool Paint=V.Color[0]>=9 && V.Color[0]==V.Color[1] && V.Color[1]==V.Color[2];
    V.Color[3]=A.Color[3]==B.Color[3] ? A.Color[3] : (Paint ? 255 : 0);
    return V;
}

inline bool Divide(const FSection& S,FRefinedSection& Out,std::size_t VertexBudget,std::size_t IndexBudget,
                   double MaxEdge=LimitCM,WheelArches Arches={})
{
    using Index=std::uint32_t;
    if (S.NumVertices>VertexBudget || S.NumIndices>IndexBudget) return false;
    auto& V=Out.Vertices;
    auto& F=Out.Indices;
    V.resize(S.NumVertices);
    std::memcpy(V.data(),S.Vertices,V.size()*sizeof(FVertex));
    F.reserve(S.NumIndices);

    // Ключ — пара индексов внутри секции. На шве совпадают координаты новой
    // вершины, но у каждой стороны остаются собственные UV, цвет и нормаль.
    std::unordered_map<std::uint64_t,Index> Midpoints;
    const auto Triangle=[&](const auto& Self,Index A,Index B,Index C,int Depth)->bool
    {
        const float* P=V[A].Position;
        const float* Q=V[B].Position;
        const float* R=V[C].Position;
        const double X=double(P[0])-Q[0], Y=double(P[1])-Q[1], Z=double(P[2])-Q[2];
        const double U=double(Q[0])-R[0], W=double(Q[1])-R[1], T=double(Q[2])-R[2];
        if (X*W==Y*U && Y*T==Z*W && Z*U==X*T) return true;
        double AB=X*X+Y*Y+Z*Z, BC=U*U+W*W+T*T;
        double CA=(X+U)*(X+U)+(Y+W)*(Y+W)+(Z+T)*(Z+T);
        if (Arches.Front && std::max({AB,BC,CA})<=MaxEdge*MaxEdge)
        {
            const auto Weight=[&](const float* L,const float* H)
            {
                const double Scale=MaxEdge/Arches.Limit(L,H,MaxEdge);
                return Scale*Scale;
            };
            AB*=Weight(P,Q);
            BC*=Weight(Q,R);
            CA*=Weight(R,P);
        }
        const double Longest=std::max({AB,BC,CA});
        if (Longest<=MaxEdge*MaxEdge)
        {
            if (F.size()+3>IndexBudget) return false;
            F.push_back(A);
            F.push_back(B);
            F.push_back(C);
            return true;
        }
        // Ограничение на случай повреждённого экспорта. У штатного кузова
        // даже самая длинная диагональ в десятки раз короче этого предела.
        if (Depth>=32) return false;
        if (Longest==BC) { const auto Prev=A; A=B; B=C; C=Prev; }
        else if (Longest==CA) { const auto Prev=C; C=B; B=A; A=Prev; }
        const auto Lo=std::min(A,B), Hi=std::max(A,B);
        const auto [It,Added]=Midpoints.emplace((std::uint64_t(Lo)<<32)|Hi,Index(V.size()));
        const Index M=It->second;
        if (Added)
        {
            if (V.size()>=VertexBudget) return false;
            auto New=Middle(V[Lo],V[Hi]);
            // При сгущении уже окрашенной сетки сохраняем градиент исходной
            // маски. Иначе на диагоналях под фарами появляются белые зубцы.
            if (MaxEdge<LimitCM) New.Color[3]=std::uint8_t((V[Lo].Color[3]+V[Hi].Color[3]+1)/2);
            V.push_back(New);
        }
        return Self(Self,A,M,C,Depth+1) && Self(Self,M,B,C,Depth+1);
    };
    for (Index I=0;I<S.NumIndices;I+=3)
        if (!Triangle(Triangle,S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2),0)) return false;
    return !F.empty();
}
}

// Секции ссылаются на Storage, его нужно держать живым до завершения AddSection.
// При неудаче не публикуем наполовину перестроенный кузов.
inline bool RefineBody(std::vector<FSection>& Sections,std::vector<FRefinedSection>& Storage,
                       double MaxEdge=Refinement::LimitCM,Refinement::WheelArches Arches={})
{
    if (Sections.empty() || Sections.size()>64) return false;
    // Комплект saray_tuned с рёбрами до 6 см содержит 588984 вершины.
    std::size_t Vertices=(MaxEdge<Refinement::LimitCM ? 640 : 512)*1024,Indices=3*512*1024;
    std::vector<FRefinedSection> Next(Sections.size());
    for (std::size_t I=0;I<Sections.size();++I)
    {
        if (!Refinement::Divide(Sections[I],Next[I],Vertices,Indices,MaxEdge,Arches)) return false;
        Vertices-=Next[I].Vertices.size();
        Indices-=Next[I].Indices.size();
    }
    Storage.swap(Next);
    for (std::size_t I=0;I<Sections.size();++I)
        Sections[I]=Storage[I].View(Sections[I].Material);
    return true;
}
}
