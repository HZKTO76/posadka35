// №93. Геометрия пены, время входа и очистка при повторе без UE.
#include "PosadkaSummitScene.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace X=PosadkaSummit;
namespace W=PosadkaWave;
using P=X::Phase;

int Mesh(int I)
{
    using namespace PosadkaStory::FirstDeck::Detail;
    const auto M=X::Part(X::Splash+I,false);
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        for (float C:V.Position) assert(std::isfinite(C));
        const auto* N=V.Normal;
        assert(std::abs(N[0]*N[0]+N[1]*N[1]+N[2]*N[2]-1.)<1.e-5);
    }
    for (std::size_t J=0;J<M.Indices.size();J+=3)
    {
        const auto At=[&](int K)
        {
            const auto* V=M.Vertices.at(M.Indices[J+K]).Position;
            return PosadkaStory::Handset::Point{V[0],V[1],V[2]};
        };
        const auto A=At(0);
        const auto N=Cross(Minus(At(1),A),Minus(At(2),A));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-15);
    }
    return int(M.Indices.size()/3);
}
}

int main()
{
    int Faces[W::Layers*2]{},Total=0;
    for (int I=0;I<W::Layers*2;++I) Total+=Faces[I]=Mesh(I);
    assert(Total==33072);
    X::Take Tower;
    Tower.DealMade=true;
    // Те же индексы у башни занимает реквизит трёх эпилогов.
    assert(X::Pieces(Tower)==X::Splash+PosadkaTape::Count);
    Tower.Now=P::Stairs;Tower.Pick=3;
    for (int I=X::Splash;I<X::Pieces(Tower);++I) assert(!X::Visible(Tower,I));
    Tower.Now=P::Tape;
    assert(X::Visible(Tower,X::Splash+int(PosadkaTape::Studio)));
    Tower={};
    Tower.DealMade=false;Tower.Split=true;
    assert(X::Pieces(Tower)==X::Splash);
    std::puts("hz,ending,entry0_s,entry1_s,peak_parts,peak_triangles,loaded_triangles");
    for (int Hz:{30,60,120}) for (int End=4;End<=7;++End)
    {
        X::Take V;
        V.Now=P::Wave;V.Pick=End==4 ? 1:2;V.WaveEnding=End;
        int Peak=0,Parts=0;
        double Entry[2]{};
        for (int Step=0;Step<=Hz*12;++Step)
        {
            if (End>=6 && Step==Hz*12)
            {
                assert(V.Now==(End==7 ? P::Years:P::Shore) && !V.AtWave());
                for (int I=X::Splash;I<X::Yard;++I)
                    assert(X::Visible(V,I)==(End==6 && (I-X::Splash)%W::Layers==W::Trail));
                break;
            }
            const double T=V.WaveTime();
            int Count=0,Draw=0;
            for (int I=0;I<W::Layers*2;++I)
            {
                const auto F=W::Surface(V,I);
                const bool U=I>=W::Layers;
                assert(F.Show==X::Visible(V,X::Splash+I));
                if (!F.Show) continue;
                assert(End!=4 && T>=W::Enter(U) && X::Moves(V,X::Splash+I));
                assert(F.Size.X>0. && F.Size.Y>0. && F.Size.Z>0. && std::isfinite(F.Yaw));
                assert(F.At.X==(U ? -88.:90.) && F.At.Z>=-643. && F.At.Z<=-635.);
                if (I%W::Layers==W::Crown && !Entry[U]) Entry[U]=T;
                if (I%W::Layers==W::Trail)
                {
                    assert(End==6 || End==7);
                    assert(std::abs(F.At.Y-X::Where(V,U).Y)<=9.001);
                }
                ++Count;Draw+=Faces[I];
            }
            Parts=std::max(Parts,Count);Peak=std::max(Peak,Draw);
            if (Step<Hz*12) V.Advance(1./Hz,0,false,false);
            else assert(Count==(End>5 ? 2:0) && V.Now==P::LastFrame);
        }
        for (bool U:{false,true}) assert(End==4 ? Entry[U]==0. :
            Entry[U]>=W::Enter(U) && Entry[U]-W::Enter(U)<1./Hz);
        assert(Peak==(End==4 ? 0:30384));
        V={};
        for (int I=X::Splash;I<X::Total;++I) assert(!X::Visible(V,I));
        std::printf("%d,%d,%.4f,%.4f,%d,%d,%d\n",Hz,End,Entry[0],Entry[1],Parts,Peak,Total);
    }
}
