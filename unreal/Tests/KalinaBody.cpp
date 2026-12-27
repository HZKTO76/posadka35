// Отдельная проверка поверхностей 1118 и пути BakeSamaraKits.
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include <cassert>
#include <iostream>
#include <set>

namespace
{
using namespace PosadkaBake;
constexpr int Id=PosadkaLineup::Kalina;
using Vintage::Point;
struct Model
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    explicit Model(int Panel) { assert(Lineup::Build(Id,Panel,Parts,Storage)); }
    const FSection& Material(unsigned M) const
    {
        for (const auto& Part:Parts) if (Part.Material==M) return Part;
        std::abort();
    }
    void Check() const
    {
        std::set<unsigned> Seen;
        assert(Parts.size()==Storage.size());
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto& Part=Parts[I];
            const auto Actual=Storage[I].View(Part.Material);
            assert(Seen.insert(Part.Material).second && Part.NumVertices && Part.NumIndices);
            assert(Part.Vertices==Actual.Vertices && Part.Indices==Actual.Indices);
            for (const auto& V:Storage[I].Vertices)
                assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.001);
        }
    }
};

void CheckShell()
{
    Model Car(0);
    Car.Check();
    const auto& Pane=Car.Material(2);
    unsigned N[2]{};
    for (unsigned I=0;I<Pane.NumVertices;++I)
    {
        const auto V=Pane.Vertex(I);
        const auto P=Point(V);
        if (std::abs(V.Normal[1])>.6) continue; // боковая форточка
        const bool Front=P.X>0.;
        const auto Expect=KalinaShape::ScreenPoint(Front,1.-2.*(V.UV[0]-2.),V.UV[1]);
        const auto Error=P-Expect;
        assert(Error.Dot(Error)<1.e-7 && V.Normal[2]>.3 && V.Normal[0]*(Front ? 1 : -1)>.3);
        ++N[Front];
    }
    assert(N[0]>1800 && N[1]>1800);
    for (int S:{-1,1})
    {
        const auto Roof=KalinaShape::RoofPoint(S,1.);
        const auto Top=KalinaShape::ScreenPoint(false,S,0.);
        assert((Top-Roof).Dot(Top-Roof)<1.e-8);
        const auto Post=KalinaShape::Post(S,3,0.);
        const auto Base=KalinaCabin::Aperture(S,2,1.,0.);
        assert((Post-Base).Dot(Post-Base)<1.e-8);
        assert(KalinaShape::Foot(2)<-108. && Post.X< -130.);
    }
    Model Whole(-1);
    Whole.Check();
    for (auto M:{1,2,3,4,5,18,22}) assert(Whole.Material(M).NumVertices>0);
}

void CheckKit(int Panel)
{
    for (int Style=0;Style<3;++Style)
    {
        Model Car(Panel);
        assert(SamaraKits::Apply(Id,Panel,Style,Car.Parts,Car.Storage));
        Car.Check();
        assert(!SamaraKits::Apply(Id,Panel,3,Car.Parts,Car.Storage));
        if (Panel==2)
        {
            const auto& Lamps=Car.Material(3);
            const auto Fog=PosadkaSamara::FogPosition(Id,Style);
            double X=0.;
            for (unsigned I=0;I<Lamps.NumVertices;++I)
            {
                const auto P=Point(Lamps.Vertex(I));
                if (std::hypot(P.Y-Fog.Y,P.Z-Fog.Z)<.4) X=std::max(X,P.X);
            }
            assert(X>Fog.X-5. && X<Fog.X);
            assert(Car.Material(18).Vertex(0).Position[0]==202.f);
        }
        if (Panel==5 || Panel==6)
        {
            const auto& Lens=Car.Material(5);
            for (unsigned I=0;I<Lens.NumVertices;++I)
                assert(Lens.Vertex(I).Position[1]*(Panel==5 ? -1 : 1)>35.);
        }
    }
}
}
int main()
{
    CheckShell();
    for (int Panel:{2,3,5,6,7}) CheckKit(Panel);
    std::cout<<"1118: обе панели остекления, кузов, 15 вариантов деталей\n";
}
