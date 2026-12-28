// g++ -std=c++20 -O3 Tests/LinkTravel.cpp -o Saved/LinkTravel
// Saved/LinkTravel > Saved/LinkTravel.csv
#include "../Source/Posadka35/PosadkaLinkSet.h"
#include "../Source/Posadka35/PosadkaStrut.h"
#include <ctime>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace
{
using namespace PosadkaHalfshaft;
using Rig=std::array<Pose,4>;
void Check(bool Pass,const char* Why)
{
    if (!Pass) throw std::runtime_error(Why);
}

Rig Stand(int Id,int Tick,int ChangedAxles=0)
{
    Rig R{};
    const double T=Tick*std::numbers::pi/180.;
    for (int I=0;I<4;++I)
    {
        if (!Enabled(Id,I) || (ChangedAxles&(1<<(I/2)))) continue;
        const auto O=PosadkaDamage::StockHub(Id,I);
        const double Angle=I<2 ? .872*std::sin(T) : 0.;
        const double Height=10.5*std::cos(2.*T+.5*I)-2.;
        const double XZ=PosadkaLineup::WheelScale(Id),Y=PosadkaLineup::WheelWidthScale(Id);
        const double C=std::cos(Angle),S=std::sin(Angle);
        R[I]={true,{{O.X,O.Y,O.Z+Height},{C*XZ,S*XZ,0.},{-S*Y,C*Y,0.},{0.,0.,XZ}},{},{}};
    }
    return R;
}

std::size_t Vertices(const LinkSet& G)
{
    std::size_t N=0;
    for (const auto& M:G.Parts) N+=M.Vertices.size();
    return N;
}

// Смена обеих осей по одной, снятие, возврат, поломка и ремонт.
void Controls(LinkSet& G,int Id)
{
    const unsigned Full=Id==20 ? 15u : 3u;
    for (int Mode:{0,1,3,2,0})
    {
        const auto P=Stand(Id,42,Mode);
        G.Update(Id,P);
        Check(G.Mask==(Full&~((Mode&1 ? 3u : 0u)|(Mode&2 ? 12u : 0u))),"catalogue");
        Check(!G.Update(Id,P),"idle changed");
        for (int I=0;I<4;++I)
        {
            const auto& M=G.Parts[I];
            Check(M.Vertices.empty()==!P[I].Fitted && M.Indices.empty()==!P[I].Fitted,"stale geometry");
            if (P[I].Fitted) Check(bool(M.ShaftIndices)==(I<2),"unexpected driven rear");
        }
    }
    auto P=Stand(Id,42);
    const auto A=G.Parts[0].Vertices.front().Position;
    const auto B=G.Parts[1].Vertices.front().Position;
    P[0].ShaftShift={.17,-.21,.22};
    P[0].HoseShift={-.07,.16,.18};
    Check(G.Update(Id,P) && G.Mask==Full,"body shift");
    Check((G.Parts[0].Vertices.front().Position-A-P[0].ShaftShift).Length()<1.e-5 &&
          (G.Parts[1].Vertices.front().Position-B).Length()<1.e-8,"fixed anchor moved");
    P[0].Hub.Origin.Z+=120.;
    Check(G.Update(Id,P) && G.Mask==(Full&~1u) && G.Parts[0].Vertices.empty(),"exploded joint");
    Check(G.Update(Id,Stand(Id,42)) && G.Mask==Full &&
          (G.Parts[0].Vertices.front().Position-A).Length()<1.e-8,"repair");
}

void Run(int Id,int Hz)
{
    const auto Before=Stand(Id,0);
    LinkSet G;
    Check(G.Update(Id,Before),"initial fit");
    const auto Topology=G.Parts;
    std::size_t Count=0;
    for (auto& M:G.Parts) Count+=M.Indices.size();
    int Uploaded=0;
    double PeakError=0.,PeakNormal=0.;
    for (int Tick=0;Tick<=720;Tick+=120/Hz)
    {
        const auto P=Stand(Id,Tick);
        Uploaded+=G.Update(Id,P);
        Check(!G.Update(Id,P) && G.Mask==(Id==20 ? 15u : 3u),"unexpected link loss");
        // В общих кадрах сравниваем с независимой постройкой без истории позы.
        LinkSet Reference;
        const bool Sample=Tick%4==0;
        if (Sample) Reference.Update(Id,P);
        for (int I=0;I<4;++I)
        {
            const auto& M=G.Parts[I];
            Check(M.Indices==Topology[I].Indices && M.Vertices.size()==Topology[I].Vertices.size(),"topology changed");
            for (std::size_t J=0;J<M.Vertices.size();++J)
            {
                const auto& V=M.Vertices[J];
                const double L=V.Normal.Length();
                Check(V.Position.Length()<300. && std::abs(L-1.)<1.e-6,"nonfinite or invalid vertex");
                PeakNormal=std::max(PeakNormal,std::abs(L-1.));
                if (Sample) PeakError=std::max(PeakError,(V.Position-Reference.Parts[I].Vertices.at(J).Position).Length());
            }
        }
    }
    Check(PeakError<.01,"stale frame");
    std::cout<<Id<<','<<Hz<<','<<Hz*6+1<<','<<Uploaded<<','<<Vertices(G)<<','<<Count/3<<','
             <<PeakNormal<<','<<PeakError*10.<<'\n';
    std::array<Rig,120> Motion;
    for (int K=0;K<120;++K) Motion[K]=Stand(Id,K*3);
    const auto Start=std::clock();
    int Writes=0;
    for (int K=0;K<1200;++K) Writes+=G.Update(Id,Motion[K%120]);
    std::cerr<<Id<<" @ "<<Hz<<" Hz, "<<Writes<<" rebuilds, "
             <<(std::clock()-Start)*1.e6/CLOCKS_PER_SEC/1200.<<" us/update CPU\n";
}
}

int main()
try
{
    std::cout<<"id,hz,frames,updates_after_initial,vertices,triangles,max_normal_error,max_pose_error_mm\n";
    LinkSet Swap;
    for (int Id:{20,22})
    {
        Controls(Swap,Id);
        for (int Hz:{30,60,120}) Run(Id,Hz);
    }
    Check(Swap.Update(1,{}) && !Vertices(Swap) && !Swap.Mask,"switch away");
    Check(!Swap.Update(1,{}) && !Swap.Update(0,{}),"idle fleet");
    return !std::cout;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
