// Раздельные оптические узлы и их объединение в цельном кузове 2115.
#include "../Source/PosadkaBake/Private/P35FifteenTail.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;

void Check(const FRefinedSection& M)
{
    assert(M.Indices.size()%3==0);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int K)->const FVertex&{return M.Vertices.at(M.Indices[I+K]);};
        const auto A=Point(At(0)),N=(Point(At(2))-A).Cross(Point(At(1))-A);
        assert(N.Dot(N)>1.e-12);
        for (int K=0;K<3;++K)
        {
            const auto& D=At(K).Normal;
            assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<1.e-5);
            assert(N.Dot({D[0],D[1],D[2]})>0.);
        }
    }
}

// Проверяем глубину у треугольников рассеивателя, в том числе там,
// где наружная часть указателя поворота сильно загибается на крыло.
void Recess(const FRefinedSection& Cover,Coachwork::V3 P)
{
    for (std::size_t I=0;I<Cover.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Point(Cover.Vertices.at(Cover.Indices[I+K]));};
        const auto A=At(0),B=At(1)-A,C=At(2)-A,Q=P-A;
        if (A.X>0. || P.Y*A.Y<=0.) continue;
        const double D=B.Y*C.Z-C.Y*B.Z;
        assert(std::abs(D)>1.e-8);
        const double U=(Q.Y*C.Z-Q.Z*C.Y)/D,V=(B.Y*Q.Z-B.Z*Q.Y)/D;
        if (U<0. || V<0. || U+V>1.) continue;
        const double Offset=Q.X-B.X*U-C.X*V;
        assert(Offset>.055 && Offset<.91);
        return;
    }
    assert(false);
}

std::size_t Test(int Panel)
{
    std::vector<FRefinedSection> Storage(3);
    auto& Trim=Storage[0];
    auto& Lit=Storage[1];
    auto& Cover=Storage[2];
    std::vector<FSection> Parts{Trim.View(1),Lit.View(4),Cover.View(5)};
    if (Panel!=14)
    {
        assert(Tail::Lamps(4,Parts,Storage));
        assert(Coachwork::ShapeBody(4,Storage));
        for (auto& M:Storage)
            for (auto& V:M.Vertices) assert(Vintage::Transform(V,FifteenBody::Form));
    }
    // Центральный стоп и передние линзы не принадлежат задним фонарям.
    if (Panel!=0)
        Vintage::Grid(Lit,1,1,[](double U,double V)
        {
            return FVertex{{-205.f,float(U),101.f+float(V)},{},{},{}};
        },true);
    if (Panel==-1)
        Vintage::Grid(Cover,1,1,[](double U,double V)
        {
            return FVertex{{193.f,42.f+float(U),61.f+float(V)},{},{},{}};
        });
    assert(FifteenTail::Apply(Panel,Parts,Storage));
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& M=Storage[I];
        assert(M.View(Parts[I].Material).Vertices==Parts[I].Vertices);
        assert(M.View(Parts[I].Material).Indices==Parts[I].Indices);
        Check(M);
    }
    unsigned Reverse=0,Indicator=0,Front=0,Stop=0;
    for (const auto& V:Trim.Vertices)
    {
        assert(!FifteenTail::Donor(V));
        const auto [X,Y,Z]=Point(V);
        const auto A=std::abs(Y);
        const double Seam=44.5+9.4*(Z-61.)/16.5;
        if (Z>=61. && Z<=77.5)
        {
            assert(Panel==-1 || (Panel==0 ? A>Seam+.17 : A<Seam-.17));
            if (Coachwork::FrontTrim::Match(V,.17,.09)) Recess(Cover,Point(V));
            if (V.Color[0]>136 && V.Color[1]>120 && A<Seam) ++Reverse;
            if (V.Color[0]>104 && V.Color[1]>24 && V.Color[2]<15 && A>66.) ++Indicator;
        }
    }
    for (const auto& V:Cover.Vertices) Front+=V.Position[0]>0.f;
    for (const auto& V:Lit.Vertices)
    {
        if (V.Position[2]>90.f) ++Stop;
        else Recess(Cover,Point(V));
    }
    assert(Front==(Panel==-1 ? 4u : 0u) && Stop==(Panel==0 ? 0u : 4u));
    assert((Indicator>80)==(Panel!=14) && (Reverse>80)==(Panel!=0));
    double W=0.,Y=0.,Z=0.;
    for (std::size_t I=0;I<Lit.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Point(Lit.Vertices.at(Lit.Indices[I+K]));};
        const auto A=At(0),B=At(1),C=At(2);
        if (A.Z>90.) continue;
        const auto N=(B-A).Cross(C-A);
        const double Area=std::sqrt(N.Dot(N));
        W+=Area;
        Y+=Area*std::abs(A.Y+B.Y+C.Y)/3.;
        Z+=Area*(A.Z+B.Z+C.Z)/3.;
    }
    if (Panel!=14)
    {
        assert(W>0.);
        assert(std::abs(Y/W-56.63)<.05 && std::abs(Z/W-67.24)<.05);
        std::cout<<"2115 MI4 "<<Y/W<<" "<<Z/W<<std::endl;
    }
    return Trim.Indices.size();
}
}

int main()
{
    const auto Fixed=Test(0),Door=Test(14);
    assert(Test(-1)==Fixed+Door);
}
