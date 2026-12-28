// Чистовая формовка кузова в покое, сантиметры UE. Не меняет материал,
// маску окраски, карту повреждений или расположение шарниров.
#pragma once
#include "P35SurfaceForm.h"

namespace PosadkaBake::BodyContour
{
using Coachwork::V3;
using Coachwork::Step;
using SurfaceForm::Point;
using SurfaceForm::Axis;
using SurfaceForm::Index;
using SurfaceForm::Key;
using SurfaceForm::Bulge;

inline V3 Add(V3 A,V3 B) { return {A.X+B.X,A.Y+B.Y,A.Z+B.Z}; }
inline V3 Mul(V3 A,double K) { return {A.X*K,A.Y*K,A.Z*K}; }
inline V3 Unit(V3 A) { return Mul(A,1./std::sqrt(std::max(1.e-24,A.Dot(A)))); }

struct Press
{
    double Back,Front,Width,Spine,Depth,Spread;
    double Waist,Bow,WidthLimit,Rake;
    double ReturnStart=-99.;
};
inline Press Profile(int Id)
{
    using namespace PosadkaLineup;
    if (Offroad(Id))
    {
        const double L=Id==9 ? 25. : 0.;
        return {82.+L,175.+L,64.,46.,.59,2.7,86.,.67,84.,0.,Id==9 ? -99. : -67.};
    }
    if (Id==PosadkaLineup::Matiz) return {91.,164.,53.,30.,1.26,11.,65.,1.05,74.75,.029};
    if (Id==PosadkaLineup::Tico) return {79.,151.,50.,35.,.62,3.,61.,.61,70.5,.008};
    if (Id==PosadkaLineup::Lanos) return {87.,194.,62.,41.,1.24,10.,69.,1.06,83.9,.028};
    if (Id==PosadkaLineup::Kalina) return {99.,193.,64.,40.,1.23,10.,71.,1.12,83.8,.029};
    if (Id==PosadkaLineup::Priora) return {98.,206.,66.,45.,1.19,9.,74.,1.03,84.,.021};
    if (TenFamily(Id) || Id==6 || Id==19)
        return {Id==6 || Id==19 ? 104. : 93.,202.,69.,46.,1.03,8.,Id==19 ? 69. : 72.,.96,84.,.017};
    if (Samara2(Id)) return {99.,199.,63.,46.,.94,6.,69.,.82,82.5,.012};
    if (PosadkaLineup::Samara(Id) || Id==8) return {100.,194.,66.,47.,.74,5.,70.,.73,82.5,.007};
    if (Id==10 || Id==11) return {89.,201.,64.,Id==10 ? 34. : 39.,.52,1.,69.,.53,83.2,0.};
    return {89.,Id==PosadkaLineup::Troyka ? 193. : 202.,65.,48.,.57,1.7,69.,.55,83.5,0.};
}

// Пологая середина капота, вытянутые к носу переходы к боковым полкам.
// Раскрытие рельефа к передку и уклон пояса у каждого кузова свои.
inline V3 Form(const Press& P,V3 Q)
{
    const auto [X,Y,Z]=Q;
    const double A=std::abs(Y);
    if (X>P.Back && X<P.Front && A<P.Width && Z>62. && Z<116.)
    {
        const double T=(X-P.Back)/(P.Front-P.Back);
        const double Rib=P.Spine-P.Spread*T*(2.-T);
        const double Tension=Bulge(2.*T-1.)*Step(62.,76.,Z)*Step(116.,111.,Z);
        const double Shoulder=.60*Bulge((A-Rib)/10.)-.27*Bulge((A-Rib+8.5)/7.);
        Q.Z+=Tension*P.Depth*(.74*Bulge(A/P.Width)+Shoulder*Step(P.Width,P.Width-11.,A));
    }
    if (X>P.ReturnStart && X<96. && A>54. && Z>20. && Z<P.Waist+17.)
    {
        const double H=Z+P.Rake*X-P.Waist;
        const double Width=Step(54.,67.,A)*Step(P.WidthLimit,P.WidthLimit-2.7,A);
        const double Span=Step(P.ReturnStart,P.ReturnStart+46.,X)*Step(96.,54.,X);
        const double Return=.78*Bulge((H+25.)/12.)+.40*Bulge((H+36.)/8.);
        const double Shoulder=.76*Bulge((H+5.)/15.)-.36*Bulge((H-8.)/7.5);
        Q.Y+=(Y>0. ? 1. : -1.)*P.Bow*Width*Span*Step(20.,33.,Z)*(Shoulder-Return);
    }
    return Q;
}

inline void Shape(const Press& D,FVertex& V)
{
    const V3 P=Point(V),Q=Form(D,P);
    if (P.Y==Q.Y && P.Z==Q.Z) return;
    constexpr double H=.01;
    const auto Diff=[&](V3 A){ return Form(D,Add(P,A))-Form(D,P-A); };
    const auto X=Diff({H,0.,0.}),Y=Diff({0.,H,0.}),Z=Diff({0.,0.,H});
    const auto N=Unit(Add(Add(Mul(Y.Cross(Z),V.Normal[0]),Mul(Z.Cross(X),V.Normal[1])),Mul(X.Cross(Y),V.Normal[2])));
    V.Position[1]=float(Q.Y); V.Position[2]=float(Q.Z);
    V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
}

// Для смежности нужен геометрический индекс. У разделённых по UV вершин
// общая позиция не означает общую нормаль, пока не проверены обе грани.
struct Seam
{
    Index A{},B{};
    V3 N{};
    double Limit{};
    int Count{};
};
struct Fan { V3 Other{}; unsigned Count{}; };
inline void Fair(FRefinedSection& Mesh,bool Refine)
{
    auto& V=Mesh.Vertices;
    const auto& F=Mesh.Indices;
    std::unordered_map<std::uint64_t,Index> Weld;
    std::vector<Index> Keys(V.size());
    for (Index K=0;K<V.size();++K)
    {
        const auto& P=V[K].Position;
        const auto Bin=[](float X) { return std::uint64_t(std::lround(X*4096.)+1048576); };
        const auto Id=(Bin(P[0])<<42)|(Bin(P[1])<<21)|Bin(P[2]);
        Keys[K]=Weld.try_emplace(Id,K).first->second;
    }
    std::vector<Fan> Fans(V.size());
    std::unordered_map<std::uint64_t,Seam> Edges;
    Edges.reserve(F.size()/2);
    for (std::size_t I=0;I<F.size();I+=3)
    {
        const Index A=F[I],B=F[I+1],C=F[I+2];
        if (V[A].Color[3]!=255 || V[B].Color[3]!=255 || V[C].Color[3]!=255 ||
            V[A].Color[0]<128 || V[B].Color[0]<128 || V[C].Color[0]<128) continue;
        const auto Area=(Point(V[C])-Point(V[A])).Cross(Point(V[B])-Point(V[A]));
        const double L2=Area.Dot(Area);
        if (L2<1.e-10) continue;
        const auto Face=Mul(Area,1./std::sqrt(L2));
        for (unsigned J=0;J<3;++J)
        {
            const auto U=F[I+J],W=F[I+(J+1)%3];
            const auto D=Point(V[W])-Point(V[U]);
            const double D2=D.Dot(D);
            if (D2<.01 || D2>256.) continue;
            auto& E=Edges[Key(Keys[U],Keys[W])];
            const double Limit=.095*std::sqrt(L2/D2);
            if (++E.Count==1)
            {
                E.A=U; E.B=W; E.N=Face; E.Limit=Limit;
                continue;
            }
            // Запрещено округлять уступы, отбортовку, материал вставки
            // или совмещать поверхности, которые просто лежат одна на другой.
            if (E.Count!=2 || Keys[E.A]!=Keys[W] || E.N.Dot(Face)<.86 ||
                Axis(V[E.A]).Dot(Axis(V[W]))<.86 || Axis(V[E.B]).Dot(Axis(V[U]))<.86)
            { E.Limit=0.; continue; }
            E.Limit=std::min(E.Limit,Limit);
            const auto Join=[&](Index S,Index T)
            {
                if (S==T) return;
                auto& H=Fans[S];
                H.Other=Add(H.Other,Axis(V[T]));
                ++H.Count;
            };
            Join(E.A,W); Join(W,E.A); Join(E.B,U); Join(U,E.B);
        }
    }
    // Нормаль на стыке берём от обеих половин штамповки, не усредняя UV.
    for (Index I=0;I<V.size();++I) if (Fans[I].Count)
    {
        auto N=Unit(Add(Axis(V[I]),Mul(Fans[I].Other,1./Fans[I].Count)));
        V[I].Normal[0]=float(N.X); V[I].Normal[1]=float(N.Y); V[I].Normal[2]=float(N.Z);
    }
    if (!Refine) return;
    std::unordered_map<std::uint64_t,SurfaceForm::Bend> Bends;
    for (const auto& Pair:Edges)
    {
        const auto& E=Pair.second;
        if (E.Count!=2 || E.Limit<.011) continue;
        // Геометрический шов получает общую нормаль, но оставляем исходный
        // контур: на границе двух островков UV разбиение может различаться.
        const auto& A=V[E.A]; const auto& B=V[E.B];
        const auto D=Point(B)-Point(A);
        const auto U=Axis(A),W=Axis(B);
        const double S=D.Dot(U),T=D.Dot(W),Len=D.Dot(D);
        if (Len<.65 || Len>196. || U.Dot(W)<.70 || S*T>.001 || S*S+T*T>.24*Len) continue;
        const double Sag=std::clamp((T-S)*.125,-.085,.085);
        if (std::abs(Sag)<.013) continue;
        auto& R=Bends[Key(E.A,E.B)];
        R.Lift=std::clamp(Sag,-E.Limit,E.Limit);
    }
    // Проверяем индексы с обеих сторон: сварка не заменяет топологию.
    for (std::size_t I=0;I<F.size();I+=3)
        for (unsigned J=0;J<3;++J)
        {
            auto It=Bends.find(Key(F[I+J],F[I+(J+1)%3]));
            if (It!=Bends.end()) ++It->second.Count;
        }
    SurfaceForm::Split(Mesh,Bends);
}

// У завальцованной резины две стороны могут опираться на одну вершину,
// хотя общей наружной нормали у них нет. Отделяем только неверный угол.
// Положение, порядок граней и развёртку сохраняем. На переходе оставляем
// касательную составляющую, чтобы блик не обрывался на отдельной грани.
inline void TrimNormals(FRefinedSection& M)
{
    auto& V=M.Vertices;
    auto& F=M.Indices;
    for (std::size_t I=0;I<F.size();I+=3)
    {
        const auto A=Point(V[F[I]]);
        const auto Face=(Point(V[F[I+2]])-A).Cross(Point(V[F[I+1]])-A);
        for (unsigned J=0;J<3;++J)
        {
            auto& K=F[I+J];
            const auto N=Axis(V[K]);
            if (N.Dot(Face)>0. || Face.Dot(Face)<1.e-20) continue;
            const auto Out=Unit(Face);
            const auto Corrected=Unit(Add(N,Mul(Out,.05-N.Dot(Out))));
            auto Corner=V[K];
            Corner.Normal[0]=float(Corrected.X);
            Corner.Normal[1]=float(Corrected.Y);
            Corner.Normal[2]=float(Corrected.Z);
            K=Index(V.size());
            V.push_back(Corner);
        }
    }
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    if (Panel< -1 || Panel>14 || (Panel>=4 && Panel<=7)) return true;
    const auto D=Profile(Id);
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto Material=Parts[K].Material;
        const bool Paint=Material==0 || Material==17 || (Material>=19 && Material<=23);
        if (!Paint && Material!=1) continue;
        auto& M=Storage[K];
        if (Panel!=2 && Panel!=3)
            for (auto& V:M.Vertices) Shape(D,V);
        if (Paint) Fair(M,Panel>=0 && !(Panel==3 && Id==PosadkaLineup::Twelve));
        // Загибы оконных уплотнителей на стойках и дверных рамках,
        // включая нижний угол у передней стойки Tico SX.
        else if (PosadkaLineup::Samara2(Id) || PosadkaLineup::TenFamily(Id) || Id==PosadkaLineup::Tico)
            TrimNormals(M);
        Parts[K]=M.View(Material);
    }
    return true;
}
}
