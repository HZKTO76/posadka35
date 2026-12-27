#include "../Source/PosadkaBake/Private/P35SamaraKits.h"
#include <cstring>
#include <cassert>
#include <iostream>
#include <map>

using namespace PosadkaBake;
using TorpFrontKit::Kit;
using TorpBumpers::Bumper;
using Pos=std::array<float,3>;
static Pos Position(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}

static void Check(int Style)
{
    FRefinedSection Paint,Trim,Lamps;
    constexpr auto Mount=PosadkaSamara::FogPosition(PosadkaLineup::Torp);
    Bumper{true}.Build(Paint,Trim);
    assert(TorpFrontKit::Apply(0,Paint,Trim,&Lamps));
    assert(!TorpFrontKit::Apply(3,Paint,Trim,&Lamps));
    std::vector<FRefinedSection> Storage{Paint,Trim,{}};
    Vintage::Grid(Storage[2],1,1,[](double U,double V)
    {
        return TorpBumpers::PaintPoint(215.,52.*(U-.5),41.9+11.*(V-.5),U,V);
    });
    std::vector<FSection> Parts{Storage[0].View(20),Storage[1].View(1),Storage[2].View(18)};
    const auto Plate=Storage[2];
    assert(SamaraKits::Apply(PosadkaLineup::Torp,2,Style,Parts,Storage));
    assert(Parts.size()==Storage.size() && Parts.size()==(Style==1 ? 4u : 3u));
    assert(Parts[2].Material==18 && Plate.Indices==Storage[2].Indices);
    assert(Plate.Vertices.size()==Storage[2].Vertices.size());
    assert(!std::memcmp(Plate.Vertices.data(),Storage[2].Vertices.data(),Plate.Vertices.size()*sizeof(FVertex)));
    assert(TorpFrontKit::Apply(Style,Paint,Trim,&Lamps));
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& V=Parts[I];
        const auto& M=I==0 ? Paint : I==1 ? Trim : I==2 ? Plate : Lamps;
        assert(V.NumIndices==M.Indices.size() && V.NumVertices==M.Vertices.size());
        for (unsigned J=0;J<V.NumIndices;++J) assert(V.IndexAt(J)==M.Indices[J]);
        for (unsigned J=0;J<V.NumVertices;++J)
        {
            const auto Copy=V.Vertex(J);
            assert(!std::memcmp(&Copy,&M.Vertices[J],sizeof(FVertex)));
        }
    }
    const Kit Shell{Style==2,Paint,Trim,&Lamps};
    std::map<std::pair<Pos,Pos>,unsigned> Links;
    double Low=100.,High=0.,Wide=0.,Arc=99.,LensFront=0.;
    int Total=0;
    for (const auto* M:{&Paint,&Trim,&Lamps})
    {
        assert(M->Indices.size()%3==0);
        std::vector<bool> Seen(M->Vertices.size());
        for (std::size_t I=0;I<M->Indices.size();I+=3)
        {
            ++Total;
            const auto V=[&](int J)->const FVertex&{return M->Vertices.at(M->Indices[I+J]);};
            const auto A=Vintage::Point(V(0));
            const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
            assert(Face.Dot(Face)>1.e-13);
            for (int J=0;J<3;++J)
            {
                const auto& P=V(J);
                const auto [X,Y,Z]=Vintage::Point(P);
                const auto& N=P.Normal;
                assert(Face.Dot({N[0],N[1],N[2]})>0.);
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                ++Links[std::minmax(Position(P),Position(V((J+1)%3)))];
                Seen[M->Indices[I+J]]=true;
                Low=std::min(Low,Z);
                High=std::max(High,X);
                Arc=std::min(Arc,std::hypot(X-129.,Z-28.));
                Wide=std::max(Wide,std::abs(Y));
                if (M==&Lamps)
                {
                    assert(Style==1);
                    assert(std::hypot(std::abs(Y)-Mount.Y,Z-Mount.Z)<=3.961);
                    assert(N[0]>.7f);
                    LensFront=std::max(LensFront,X);
                }
                if (M!=&Trim) for (const float U:P.UV) assert(U>=0.f && U<=1.f);
            }
        }
        assert(std::all_of(Seen.begin(),Seen.end(),[](bool U){return U;}));
    }
    std::cout<<Style<<" : "<<Total<<" triangles, low "<<Low<<" high "<<High<<" width "<<Wide
             <<" arc "<<Arc<<std::endl;
    assert(Wide<83.2 && Arc>35.5 && Low>16.5 && Total<32000);
    assert(Style==1 ? High<215. && Low>18. : High>216. && High<217. && Low<17.);
    if (Style==1)
    {
        assert(Parts[3].Material==3 && std::abs(Mount.X-LensFront-.35)<.001);
        for (int S:{-1,1})
            for (int J=0;J<48;++J)
            {
                const auto L=[&](int I)
                {
                    const auto T=I*TorpFrontKit::Tau/48.;
                    return Pos{float(Mount.X-1.11),float(S*Mount.Y+3.96*std::cos(T)),float(Mount.Z+3.96*std::sin(T))};
                };
                assert(Links.at(std::minmax(L(J),L(J+1)))==2);
            }
    }
    else assert(Lamps.Indices.empty() && Lamps.Vertices.empty());
    const auto At=[&](int I,int J){return Position(Shell.Skin(I,J));};
    for (int I=-Kit::End;I<=Kit::End;++I)
    {
        assert(At(I,0)==Position(Bumper{true}.At(I,0,false)));
        if (std::abs(I)>=Bumper::Wall)
            for (int J=0;J<=Kit::Last;++J) assert(At(I,J)==Position(Bumper{true}.At(I,J,false)));
        if (I<Kit::End)
            assert(Links.at(std::minmax(At(I,Kit::Split),At(I+1,Kit::Split)))==2);
    }
    for (int S:{-1,0,1})
    {
        const int L=S<0 ? -Kit::Outer : S>0 ? Kit::Right : -Kit::Left;
        const int R=S<0 ? -Kit::Right : S>0 ? Kit::Outer : Kit::Left;
        for (int J:{Kit::Top,Kit::Bottom}) for (int I=L;I<R;++I)
            assert(Links.at(std::minmax(At(I,J),At(I+1,J)))==2);
        for (int I:{L,R}) for (int J=Kit::Top;J<Kit::Bottom;++J)
            assert(Links.at(std::minmax(At(I,J),At(I,J+1)))==2);
    }
    for (const auto& E:Links) assert(E.second<=2);
}

int main()
{
    Check(1);
    Check(2);
}
