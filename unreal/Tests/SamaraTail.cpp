#include "../Source/PosadkaBake/Private/P35SamaraShell.h"
#include <cassert>
#include <iostream>

using namespace PosadkaBake;
using Coachwork::FrontTrim::Match;
using Vintage::Point;

// Проверяем зазор до фактических треугольников, а не до формулы линзы.
static double Gap(const FRefinedSection& Cover,Coachwork::V3 P)
{
    for (std::size_t K=0;K<Cover.Indices.size();K+=3)
    {
        auto At=[&](int J){return Point(Cover.Vertices.at(Cover.Indices[K+J]));};
        const auto A=At(0),B=At(1)-A,C=At(2)-A,D=P-A;
        const double Den=B.Y*C.Z-C.Y*B.Z;
        assert(std::abs(Den)>1.e-5);
        const double U=(D.Y*C.Z-C.Y*D.Z)/Den,V=(B.Y*D.Z-D.Y*B.Z)/Den;
        if (U>=-1.e-5 && V>=-1.e-5 && U+V<=1.00001) return D.X-U*B.X-V*C.X;
    }
    assert(false);
    return 0.;
}

static void Check(int Id)
{
    const int Model=PosadkaLineup::Cars[Id].Source;
    std::vector<FRefinedSection> Parts(3);
    auto& Trim=Parts[0];
    auto& Lit=Parts[1];
    auto& Glass=Parts[2];
    std::vector<FSection> Views{Trim.View(1),Lit.View(4),Glass.View(5)};
    assert(Tail::Lamps(Model,Views,Parts));
    assert(Coachwork::ShapeBody(Model,Parts));
    if (Id!=2) assert(Samara::Build(Id,0,Views,Parts));
    assert(Glass.Vertices.size()==714);
    auto Cover=Glass;
    assert(Sputniki::Apply(Id,0,Views,Parts));
    assert(Trim.View(1).Vertices==Views[0].Vertices && Trim.View(1).Indices==Views[0].Indices);
    assert(Cover.Indices==Glass.Indices);
    assert(Glass.Vertices.size()==Cover.Vertices.size());
    auto Form=[Id](Coachwork::V3 P){ return Sputniki::Form(Id,P); };
    // Две светящиеся секции на борт, штатные интервалы включают края линз.
    int Centers=0;
    for (const auto& V:Lit.Vertices)
    {
        assert(V.UV[0]>=0.f && V.UV[0]<=1.f && V.UV[1]>=0.f && V.UV[1]<=1.f);
        if (V.UV[0]!=.5f || V.UV[1]!=.5f) continue;
        Sputniki::RearLamp Lamp;
        assert(Lamp.Read(V.Position[1]<0.f ? -1 : 1,Cover));
        const auto P=Point(V);
        auto Near=[&](double U)
        {
            auto Q=Lamp.Sample(U,.5);
            Q.X+=.301;
            const auto D=P-Form(Q);
            return D.Dot(D)<1.e-6;
        };
        assert(Near(.1265) || Near(.677));
        ++Centers;
    }
    assert(Centers==4);

    for (auto& V:Cover.Vertices) assert(Vintage::Transform(V,Form));
    assert(std::memcmp(Cover.Vertices.data(),Glass.Vertices.data(),714*sizeof(FVertex))==0);
    const auto Corner=std::find_if(Trim.Vertices.begin(),Trim.Vertices.end(),
        [](const FVertex& V){return Match(V,.215,.16);});
    assert(Corner!=Trim.Vertices.end());
    const auto Internal=std::size_t(Corner-Trim.Vertices.begin());
    assert(SamaraShell::Apply(Id,Views,Parts));
    for (int S:{-1,1})
    {
        Sputniki::RearLamp Lamp;
        assert(Lamp.Read(S,Glass));
        unsigned Side=0;
        for (std::size_t I=Internal;I<Trim.Vertices.size();++I)
        {
            const auto& V=Trim.Vertices[I];
            if (Match(V,.215,.16) && S*V.Normal[1]>.64f &&
                S*V.Position[1]>(Id==13 ? 71.5f : 76.5f)) ++Side;
        }
        assert(Side>=20);
        // Совпадение всех 17 узлов на стыке с завёрнутой частью указателя.
        for (const auto& Row:Lamp.Points)
            assert(std::any_of(Trim.Vertices.begin()+Internal,Trim.Vertices.end(),[&](const FVertex& V)
            {
                const auto D=Point(V)-Row[20];
                return Match(V,.215,.16) && D.Dot(D)<1.e-9;
            }));
    }
    unsigned Count=0,Reflectors=0,Reverse=0,Amber=0;
    double Low=1.,High=0.;
    for (auto* G:{&Lit,&Trim})
    {
        for (std::size_t I=0;I<G->Indices.size();I+=3)
        {
            const auto At=[&](int J)->const FVertex&{return G->Vertices.at(G->Indices[I+J]);};
            // Не учитываем заводскую монтажную рамку и брызговики.
            if (Match(At(0),.59,.04) || At(0).Position[2]<50.f) continue;
            const auto A=Point(At(0));
            const auto Face=(Point(At(2))-A).Cross(Point(At(1))-A);
            assert(Face.Dot(Face)>1.e-10);
            for (int J=0;J<3;++J)
            {
                const auto& N=At(J).Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                assert(Face.Dot({N[0],N[1],N[2]})>0.);
            }
            ++Count;
        }
        for (std::size_t I=0;I<(G==&Lit ? Lit.Vertices.size() : Internal);++I)
        {
            const auto& V=G->Vertices[I];
            if (Match(V,.59,.04) || V.Position[2]<50.f) continue;
            const auto D=Gap(Glass,Point(V));
            Low=std::min(D,Low); High=std::max(D,High);
            if (G==&Lit) continue;
            assert(!Match(V,.21,.23) && !Match(V,.23,.44) && !Match(V,.27,.22) && !Match(V,.20,.34));
            Reflectors+=Match(V,.18,.14);
            Reverse+=Match(V,.18,.59);
            Amber+=Match(V,.17,.12);
        }
    }
    // У прежних пяти ячеек было 8256 треугольников на пару фонарей.
    assert(Count<=8256 && Lit.Vertices.size()>1000);
    assert(Reflectors && Reverse && Amber);
    std::cout<<"Samara "<<Id<<" triangles "<<Count<<" clearance (cm) "<<Low<<".."<<High<<std::endl;
    assert(Low>.06 && High<.9 && High-Low>.38);
}

int main()
{
    for (int Id:{2,12,13}) Check(Id);
}
