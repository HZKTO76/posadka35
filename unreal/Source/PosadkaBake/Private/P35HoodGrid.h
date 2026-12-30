// Устойчивое разбиение тонкого листа до экспорта в UE. Все размеры
// в локальных сантиметрах. В игре нет дополнительного прохода по сетке.
#pragma once
#include "P35Refine.h"
#include "../../Posadka35/PosadkaLineup.h"
#include "../../Posadka35/PosadkaBodyField.h"
#include <array>
#include <cmath>
#include <set>
#include <unordered_map>

namespace PosadkaBake::HoodGrid
{
using Index=std::uint32_t;
struct Point
{
    double X,Y,Z;
    Point operator-(Point B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    double Dot(Point B) const {return X*B.X+Y*B.Y+Z*B.Z;}
    Point Cross(Point B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double Norm() const {return std::sqrt(Dot(*this));}
};

// Косинус наибольшего угла. Чем ближе к -1, тем легче при сгибе
// средней вершине пересечь хорду между крайними точками грани.
inline double Worst(Point A,Point B,Point C)
{
    const auto X=A-B,Y=B-C,Z=C-A;
    const double P=X.Dot(X),Q=Y.Dot(Y),R=Z.Dot(Z);
    if (!(P>1.e-8 && Q>1.e-8 && R>1.e-8)) return -1.;
    if (P>=Q && P>=R) return (Q+R-P)*.5/std::sqrt(Q*R);
    if (Q>=R) return (P+R-Q)*.5/std::sqrt(P*R);
    return (P+Q-R)*.5/std::sqrt(P*Q);
}

// Сначала улучшаем диагонали почти плоских четырёхугольников.
// Соседство только по общим индексам внутри материала, без сварки швов.
inline void Improve(FRefinedSection& S)
{
    auto& F=S.Indices;
    const auto P=[&](Index I)
    {
        const auto* V=S.Vertices[I].Position;
        return Point{V[0],V[1],V[2]};
    };
    const auto Key=[](Index A,Index B){return (std::uint64_t(A)<<32)|B;};
    std::unordered_map<std::uint64_t,Index> Across;
    const auto Next=[](Index I){return I%3==2 ? I-2:I+1;};
    Across.reserve(F.size());
    for (Index I=0;I<F.size();++I)
    {
        // Не менять неоднозначную диагональ на неманифолдном участке.
        if (!Across.emplace(Key(F[I],F[Next(I)]),I).second) return;
    }
    for (int Pass=0;Pass<12;++Pass)
    {
        bool Changed=false;
        for (Index I=0;I<F.size();++I)
        {
            const Index J=Next(I),K=Next(J);
            const Index A=F[I],B=F[J],C=F[K];
            const auto AC=P(A)-P(C),BC=P(B)-P(C);
            if (AC.Dot(BC)>=0.) continue;
            auto Find=Across.find(Key(B,A));
            if (Find==Across.end()) continue;
            const Index R=Find->second,T=Next(R),U=Next(T),D=F[U];
            if (D==C || Across.contains(Key(C,D)) || Across.contains(Key(D,C))) continue;
            const double Old=std::min(Worst(P(A),P(B),P(C)),Worst(P(A),P(B),P(D)));
            if (!(Old<-.38)) continue;
            const double New=std::min(Worst(P(A),P(C),P(D)),Worst(P(B),P(C),P(D)));
            if (New<Old+.02) continue;
            const auto N=AC.Cross(BC),M=(P(B)-P(D)).Cross(P(A)-P(D));
            if (N.Dot(M)<=.94*N.Norm()*M.Norm()) continue;
            const auto Ref=Point{N.X+M.X,N.Y+M.Y,N.Z+M.Z};
            const auto A0=(P(C)-P(D)).Cross(P(A)-P(D)),B0=(P(D)-P(C)).Cross(P(B)-P(C));
            if (A0.Dot(Ref)<=.94*A0.Norm()*Ref.Norm() || B0.Dot(Ref)<=.94*B0.Norm()*Ref.Norm()) continue;
            // Ограничиваем расстояние между диагоналями до 0,45 мм.
            const auto Cross=(P(A)-P(B)).Cross(P(C)-P(D));
            if (std::abs(AC.Dot(Cross))>=.045*Cross.Norm()) continue;
            Across.erase(Key(A,B));
            Across.erase(Key(B,A));
            F[I]=C; F[J]=D; F[K]=B;
            F[R]=D; F[T]=C; F[U]=A;
            for (const Index E:{I,J,K,R,T,U}) Across[Key(F[E],F[Next(E)])]=E;
            Changed=true;
        }
        if (!Changed) break;
    }
}

// Для разрезов, напротив, находим все копии ребра по координатам,
// включая UV-швы и границы секций. У каждой стороны остаётся своя нормаль.
using Key=std::array<float,6>;
inline Key Edge(const float* A,const float* B)
{
    if (std::lexicographical_compare(B,B+3,A,A+3)) std::swap(A,B);
    return {A[0],A[1],A[2],B[0],B[1],B[2]};
}

inline double Length2(const float* A,const float* B)
{
    const double X=double(A[0])-B[0],Y=double(A[1])-B[1],Z=double(A[2])-B[2];
    return X*X+Y*Y+Z*Z;
}

inline double Knot(const float* A,const float* B,int Axis)
{
    using Field=PosadkaDamage::Field;
    const double Extent=Axis ? 100.:225.;
    const double Step=2.*Extent/((Axis ? Field::Depth:Field::Width)-1);
    return std::round((.5*(double(A[Axis])+B[Axis])+Extent)/Step)*Step-Extent;
}

inline FVertex Intersect(const FVertex& A,const FVertex& B,int Axis)
{
    if (A.Position[Axis]>B.Position[Axis]) return Intersect(B,A,Axis);
    const double X=Knot(A.Position,B.Position,Axis);
    const double T=(X-A.Position[Axis])/(double(B.Position[Axis])-A.Position[Axis]);
    const auto Mix=[&](double U,double V){return U+T*(V-U);};
    FVertex V{};
    for (int K=0;K<3;++K)
    {
        V.Position[K]=float(Mix(A.Position[K],B.Position[K]));
        V.Normal[K]=float(Mix(A.Normal[K],B.Normal[K]));
        V.Color[K]=std::uint8_t(Mix(A.Color[K],B.Color[K])+.5);
    }
    for (int K=0;K<2;++K) V.UV[K]=float(Mix(A.UV[K],B.UV[K]));
    const double Length=std::hypot(double(V.Normal[0]),double(V.Normal[1]),double(V.Normal[2]));
    for (int K=0;K<3;++K) V.Normal[K]=Length>1.e-6 ? float(V.Normal[K]/Length) : A.Normal[K];
    V.Color[3]=std::uint8_t(Mix(A.Color[3],B.Color[3])+.5);
    return V;
}

inline void Mark(const FRefinedSection& Section,std::set<Key>& Cuts,int Axis)
{
    const auto& V=Section.Vertices;
    const auto& F=Section.Indices;
    for (std::size_t I=0;I<F.size();I+=3)
    {
        const float* P[3]={V[F[I]].Position,V[F[I+1]].Position,V[F[I+2]].Position};
        const auto Min=int(std::min_element(P,P+3,[Axis](auto A,auto B){return A[Axis]<B[Axis];})-P);
        const auto Max=int(std::max_element(P,P+3,[Axis](auto A,auto B){return A[Axis]<B[Axis];})-P);
        if (Min==Max) continue;
        const auto L=P[Min],H=P[Max],M=P[3-Min-Max];
        const double Q=Knot(L,H,Axis);
        // Не оставляем обрезки короче 1,5 мм у узла сетки.
        if (L[Axis]+.15>=Q || H[Axis]-.15<=Q) continue;
        const double T=(double(M[Axis])-L[Axis])/(double(H[Axis])-L[Axis]);
        const int J=1-Axis;
        const double Y=M[J]-L[J]-T*(double(H[J])-L[J]), Z=M[2]-L[2]-T*(double(H[2])-L[2]);
        // Погрешность хорды для излома в Q с единичным скачком
        // наклона. Сравниваем с шириной в поперечном сечении через M.
        // Вдоль X берём запас 4 при поперечном сжатии листа. Вдоль
        // самого сжатия достаточен меньший запас 1,5.
        const double Weight=std::min(T*(H[Axis]-Q),(1.-T)*(Q-L[Axis]));
        if (Weight*(Axis ? 1.5:4.)<std::sqrt(Y*Y+Z*Z)) continue;
        Cuts.insert(Edge(L,H));
    }
}

inline void Cut(FRefinedSection& Section,const std::set<Key>& Cuts,int Axis)
{
    auto& V=Section.Vertices;
    auto& F=Section.Indices;
    std::unordered_map<std::uint64_t,Index> Created;
    std::vector<Index> Out;
    Out.reserve(F.size());
    const auto Split=[&](const auto& Self,Index A,Index B,Index C)->void
    {
        const Index Tri[]={A,B,C};
        int At=-1;
        double Longest=0.;
        for (int I=0;I<3;++I)
        {
            const auto* P=V[Tri[I]].Position;
            const auto* Q=V[Tri[(I+1)%3]].Position;
            const double L=Length2(P,Q);
            if (L>Longest && Cuts.contains(Edge(P,Q))) {At=I; Longest=L;}
        }
        if (At<0) {Out.insert(Out.end(),{A,B,C});return;}
        const Index U=Tri[At],W=Tri[(At+1)%3],T=Tri[(At+2)%3];
        const auto Id=(std::uint64_t(std::min(U,W))<<32)|std::max(U,W);
        const auto [It,New]=Created.try_emplace(Id,Index(V.size()));
        if (New) V.push_back(Intersect(V[U],V[W],Axis));
        const Index M=It->second;
        Self(Self,U,M,T);
        Self(Self,M,W,T);
    };
    for (std::size_t I=0;I<F.size();I+=3) Split(Split,F[I],F[I+1],F[I+2]);
    F.swap(Out);
}

inline bool Fit(std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Id)
{
    if (Parts.size()!=Storage.size()) return false;
    for (auto& S:Storage) Improve(S);
    // Соседняя грань после разреза может сама стать узкой. Каждый
    // разрез попадает на границу ячейки, повторно ту же точку не делим.
    // На короткой полке Matiz и у воздухозаборника Нивы сохраняем
    // парные ряды вершин. Там достаточно смены диагоналей.
    // У 2114 длинные поперечные грани у носа также переходят через
    // столбцы Y. Проверяем их после продольных срезов.
    const int Axes=Id==PosadkaLineup::Matiz || PosadkaLineup::Offroad(Id) ? 0 :
                   Id==PosadkaLineup::Torp ? 2:1;
    for (int Axis=0;Axis<Axes;++Axis) for (;;)
    {
        std::set<Key> Cuts;
        for (const auto& S:Storage) Mark(S,Cuts,Axis);
        if (Cuts.empty()) break;
        std::size_t Vertices=0,Indices=0;
        for (auto& S:Storage)
        {
            Cut(S,Cuts,Axis);
            Vertices+=S.Vertices.size();
            Indices+=S.Indices.size();
        }
        if (Vertices>640*1024 || Indices>3*512*1024) return false;
    }
    for (std::size_t I=0;I<Storage.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
