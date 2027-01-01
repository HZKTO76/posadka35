// №92. Вне редактора выполнить ./TermsProps > terms-props.csv
#include "../Source/Posadka35/PosadkaTermsProps.h"
#include "../Source/Posadka35/PosadkaTermsPose.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
namespace Props=PosadkaTerms::Props;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
Point Read(const float* V){return {V[0],V[1],V[2]};}
double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}
void Check(const char* Name,const Mesh& M,bool Rail)
{
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    std::set<unsigned> Colours;
    float Lo[]={9999,9999,9999},Hi[]={-9999,-9999,-9999};
    int Solid=0,Grip=0;
    std::array<bool,18> Post{};
    for (const auto& V:M.Vertices)
    {
        const Point N=Read(V.Normal),P=Read(V.Position);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float T:V.UV) assert(T>=-13.f && T<=-12.f);
        assert(V.Color[3]==255);
        Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        for (int K=0;K<3;++K)
        {
            assert(std::isfinite(V.Position[K]));
            Lo[K]=std::min(Lo[K],V.Position[K]);Hi[K]=std::max(Hi[K],V.Position[K]);
        }
        if (Rail)
        {
            const double Above=P.Z-Props::Detail::Shoulder(P.X,P.Y);
            assert(Above>=-4.5 && Above<=82.);
            if (Above<0.)
            {
                const int I=int(std::lround((P.X+1400.)/200.));
                assert(I>=0 && I<18 && std::abs(P.X+1400.-200.*I)<7. && std::abs(P.Y+445.)<8.);
                Post[I]=true;
            }
        }
        else
        {
            if (P.X>16.99 && std::abs(P.Y)<.01 && std::abs(P.Z-5.77)<.01) ++Solid;
            if (std::abs(P.Z)<4. && std::abs(P.X)<2.5 && std::abs(P.Y)>1.68) ++Grip;
        }
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto N=Cross(Minus(Read(B.Position),Read(A.Position)),Minus(Read(C.Position),Read(A.Position)));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        assert(Dot(N,N)>1.e-15 && Dot(N,D)<0.);
    }
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Name,
        M.Vertices.size(),M.Indices.size()/3,Colours.size(),Lo[0],Hi[0],Lo[1],Hi[1],Lo[2],Hi[2]);
    if (Rail)
    {
        assert(Lo[0]==-1500.f && Hi[0]==2100.f && Lo[1]>-458.f && Hi[1]<-411.f);
        assert(Colours.size()>=27 && M.Vertices.size()<95000);
        assert(std::all_of(Post.begin(),Post.end(),[](bool V){return V;}));
    }
    else
    {
        assert(Lo[0]>=-5.f && Hi[0]<=17.f && Lo[1]>=-1.85f && Hi[1]<=1.85f);
        assert(Lo[2]>=-6.6f && Hi[2]<=7.5f && Solid && Grip>=150 && Colours.size()>=5);
    }
}
}
int main(int Argc,char** Argv)
{
    if (Argc>1 && std::string_view(Argv[1])=="--height")
    {
        double X,Y;
        while (std::scanf("%lf%lf",&X,&Y)==2)
            std::printf("%.8f\n",Y<-370. ? Props::Detail::Shoulder(X,Y):PosadkaClash::Road::Height(X,Y));
        return 0;
    }
    if (Argc>1 && std::string_view(Argv[1])=="--walk")
    {
        PosadkaTerms::Take V;
        V.Start.Clock=16.;
        V.Start.Game.Now=PosadkaBend::Phase::Done;
        const auto Car=PosadkaClash::Position(V.Start,PosadkaClash::Patrol);
        std::printf("%.8f %.8f %.8f %.8f %.8f %.8f\n",Car.X,Car.Y,Car.Z,Car.Yaw,Car.Pitch,Car.Roll);
        for (int Id=0;Id<3;++Id)
        {
            const PosadkaTerms::Players::Path Walk(V,Id);
            for (int Frame=0;Frame<=7*120;++Frame)
            {
                const auto P=Walk.At(Frame/120.);
                std::printf("%.6f %.6f %.6f\n",P.X,P.Y,P.Z);
            }
        }
        return 0;
    }
    std::puts("prop,vertices,triangles,colours,x_min,x_max,y_min,y_max,z_min,z_max");
    Check("rail",Props::Rail(),true);
    Check("pistol",Props::Pistol(),false);
}
