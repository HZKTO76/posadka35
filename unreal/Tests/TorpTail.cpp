#include "../Source/PosadkaBake/Private/P35TorpTail.h"
#include <cassert>
#include <iostream>

using namespace PosadkaBake;
using Coachwork::FrontTrim::Match;
using Vintage::Point;

// Из-за сильного загиба на крыло проверяем преломляющие грани под
// реальными треугольниками стекла, независимо от параметризации оптики.
static void UnderLens(const FRefinedSection& Glass,Coachwork::V3 P)
{
    for (std::size_t K=0;K<Glass.Indices.size();K+=3)
    {
        auto At=[&](int J){return Point(Glass.Vertices.at(Glass.Indices[K+J]));};
        const auto A=At(0),B=At(1)-A,C=At(2)-A,D=P-A;
        const double Det=B.Y*C.Z-C.Y*B.Z;
        const double U=(D.Y*C.Z-C.Y*D.Z)/Det,V=(B.Y*D.Z-D.Y*B.Z)/Det;
        if (U<0. || V<0. || U+V>1.) continue;
        const double Gap=D.X-U*B.X-V*C.X;
        assert(Gap>.06 && Gap<1.);
        return;
    }
    assert(false);
}

static void Check(int Panel)
{
    std::vector<FRefinedSection> Storage(3);
    auto& Trim=Storage[0];
    auto& Lit=Storage[1];
    auto& Glass=Storage[2];
    std::vector<FSection> Parts{Trim.View(1),Lit.View(4),Glass.View(5)};
    assert(Tail::Lamps(3,Parts,Storage));
    assert(Coachwork::ShapeBody(3,Storage));
    // В цельном меше к задним стёклам добавлены передние.
    if (Panel==-1)
        Vintage::Grid(Glass,1,1,[](double U,double V)
        {
            return FVertex{{200.f,60.f+float(U),64.f+float(V)},{},{},{}};
        });
    const auto Original=Glass;
    assert(TorpTail::Apply(14,Parts,Storage));
    assert(std::memcmp(Glass.Vertices.data(),Original.Vertices.data(),714*sizeof(FVertex))==0);
    assert(TorpTail::Apply(Panel,Parts,Storage));
    assert(Glass.Indices==Original.Indices);
    assert(Glass.Vertices.size()==Original.Vertices.size());
    for (std::size_t I=714;I<Glass.Vertices.size();++I)
        assert(std::memcmp(&Glass.Vertices[I],&Original.Vertices[I],sizeof(FVertex))==0);
    double Sum=0.,Y=0.,Z=0.;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        const auto& Section=Storage[I];
        const auto View=Section.View(Parts[I].Material);
        assert(View.Indices==Parts[I].Indices && View.Vertices==Parts[I].Vertices);
        assert(View.NumIndices==Parts[I].NumIndices && View.NumVertices==Parts[I].NumVertices);
        for (std::size_t K=0;K<Section.Indices.size();K+=3)
        {
            auto At=[&](int J)->const FVertex&{return Section.Vertices.at(Section.Indices[K+J]);};
            const auto A=Point(At(0)),Face=(Point(At(2))-A).Cross(Point(At(1))-A);
            assert(Face.Dot(Face)>1.e-10);
            for (int J=0;J<3;++J)
            {
                const auto& N=At(J).Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                assert(Face.Dot({N[0],N[1],N[2]})>0.);
                if (&Section==&Lit)
                {
                    const double W=std::sqrt(Face.Dot(Face));
                    Y+=std::abs(Point(At(J)).Y)*W;
                    Z+=Point(At(J)).Z*W;
                    Sum+=W;
                }
            }
        }
    }
    std::cout<<"2114 panel "<<Panel<<" MI4 |Y| "<<Y/Sum<<" Z "<<Z/Sum<<std::endl;
    for (int S:{-1,1})
    {
        Sputniki::RearLamp Lamp;
        assert(Lamp.Read(S,Glass));
        unsigned Centers=0,Amber=0,Clear=0,Ruby=0;
        for (const auto& V:Lit.Vertices)
        {
            if (S*V.Position[1]<0.f) continue;
            UnderLens(Glass,Point(V));
            for (float T:V.UV) assert(T>=0.f && T<=1.f);
            if (V.UV[0]==.5f && V.UV[1]==.5f) ++Centers;
        }
        for (const auto& V:Trim.Vertices)
        {
            if (S*V.Position[1]<0.f) continue;
            assert(!Match(V,.59,.04) && !Match(V,.21,.23) && !Match(V,.23,.44));
            if (Match(V,.17,.12) || Match(V,.18,.59) || Match(V,.18,.14))
                UnderLens(Glass,Point(V));
            if (Match(V,.17,.12) && S*V.Position[1]>76.f) ++Amber;
            if (Match(V,.18,.59) && V.Position[2]<74.f) ++Clear;
            if (Match(V,.18,.14) && V.Position[2]>74.f) ++Ruby;
        }
        assert(Centers==2 && Amber>40 && Clear>180 && Ruby>180);
        for (int J=0;J<=16;++J)
        {
            for (int I=0;I<=20;++I)
            {
                if (J!=0 && J!=16 && I!=0 && I!=20) continue;
                const auto Q=Lamp.Points[J][I];
                if (I==20) assert(S*Q.Y>77.8 && S*Q.Y<79.);
                assert(std::any_of(Trim.Vertices.begin(),Trim.Vertices.end(),[&](const FVertex& V)
                {
                    const auto D=Point(V)-Q;
                    return Match(V,.28,.13) && D.Dot(D)<1.e-9;
                }));
            }
        }
    }
}

int main()
{
    for (int Panel:{0,-1}) Check(Panel);
}
