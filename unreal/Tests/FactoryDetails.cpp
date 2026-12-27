// c++ -std=c++20 -O2 unreal/Tests/FactoryDetails.cpp -o /tmp/details && /tmp/details
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35FactoryDetails.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Vintage::Point;
unsigned Checked=0;
void Inspect(const fs::path& File,int Id,int Panel,double Limit=6.)
{
    std::vector<FSection> Parts;
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    assert(!Parse(Bytes,Parts));
    const int Model=PosadkaLineup::Cars[Id].Source;
    std::vector<std::vector<FVertex>> Fit;
    Coachwork::SeatRails(Model,Parts,Fit);
    FRefinedSection Arches;
    if (Model) assert(Arch::Fit(Model,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,Limit,Arch::Detail(Limit==6. ? Model : 0)));
    assert(Coachwork::Dress(Model,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Model,Storage));
    assert(Coachwork::Finish(Model,Parts,Storage));
    if (Id>=5) assert(Lineup::ShapeVersion(Id,Panel,Parts,Storage));
    const auto Index=std::find_if(Parts.begin(),Parts.end(),[](const auto& S){return S.Material==1;})-Parts.begin();
    auto& M=Storage.at(Index);
    const auto Before=M.Indices.size();
    const auto Old=Parts;
    const bool Clear=PosadkaLineup::Offroad(Id) || ((Id==8 || Id==12) && Panel>=12);
    std::array<FactoryDetails::Bounds,6> Anchors;
    for (const auto& V:M.Vertices)
    {
        const int Slot=FactoryDetails::Fixture(V,Id==0);
        if (Slot) Anchors[Slot-8].Add(Point(V));
    }
    if (!FactoryDetails::Build(Id,Panel,Parts,Storage))
    {
        std::cerr<<"Fit failed "<<Id<<" "<<File<<" panel="<<Panel<<" limit="<<Limit<<"\n";
        std::abort();
    }
    if ((Before==M.Indices.size())!=Clear)
    {
        std::cerr<<"Missing "<<Id<<" "<<File<<" panel="<<Panel<<"\n";
        std::abort();
    }
    for (std::size_t K=0;K<Storage.size();++K)
    {
        assert(Parts[K].Material==Old[K].Material);
        assert(Parts[K].Vertices==Storage[K].View(0).Vertices && Parts[K].Indices==Storage[K].View(0).Indices);
        if (Parts[K].Material!=1) assert(Parts[K].Vertices==Old[K].Vertices && Parts[K].Indices==Old[K].Indices);
    }
    if (Clear) return;
    unsigned Start=unsigned(M.Vertices.size());
    for (auto I:M.Indices)
    {
        const auto& V=M.Vertices.at(I);
        if (V.Color[0]==3 && V.Color[1]==3 && V.Color[2]==4 &&
            Coachwork::FrontTrim::Match(V,.68,.01)) Start=std::min(Start,I);
    }
    assert(Start<M.Vertices.size());
    const auto Paint=std::find_if(Parts.begin(),Parts.end(),[](const auto& S)
    {
        return !S.Material || S.Material==17 || (S.Material>=19 && S.Material<=23);
    })-Parts.begin();
    for (int Slot=8;Slot<=13;++Slot)
    {
        const int Sign=Slot%2 ? 1 : -1;
        auto B=Anchors[Slot-8];
        if (B.A>B.B) continue;
        // У 2114 повторитель перенесён с носка крыла ближе к двери.
        if (Id==PosadkaLineup::Torp && Slot<=9)
        {
            B.A=103.-4.39; B.B=103.+4.39;
            B.C=66.-1.96; B.D=66.+1.96;
        }
        const FactoryDetails::Patch Surface(Storage.at(Paint),Sign,.5*(B.A+B.B),.5*(B.C+B.D));
        double Min=10.,Max=-10.;
        for (unsigned K=Start;K<M.Vertices.size();++K)
        {
            const auto [X,Y,Z]=Point(M.Vertices[K]);
            if (Y*Sign<0 || X<B.A-2. || X>B.B+2.) continue;
            const double Gap=Y*Sign-Surface.Skin(X,Z);
            Min=std::min(Min,Gap);
            Max=std::max(Max,Gap);
        }
        assert(Min>=-.26 && Min<-.1 && Max>.89 && Max<3.74);
    }
    unsigned Touch=0,Peak=0,Count=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int K){return M.Vertices.at(M.Indices[I+K]);};
        if (M.Indices[I]<Start) continue;
        const auto A=Point(Read(0));
        const auto Face=(Point(Read(1))-A).Cross(Point(Read(2))-A);
        for (int K=0;K<3;++K)
        {
            const auto V=Read(K);
            const Coachwork::V3 N{V.Normal[0],V.Normal[1],V.Normal[2]};
            assert(std::abs(N.Dot(N)-1.)<1.e-5);
            if (!(Face.Dot(N)<0.))
            {
                std::cerr<<"Winding "<<Id<<" "<<File<<" tri "<<Count<<" K="<<K
                         <<" XYZ "<<A.X<<" "<<A.Y<<" "<<A.Z<<" dot="<<Face.Dot(N)<<"\n";
                std::abort();
            }
            if (Panel>=0) assert((Panel%2 ? 1. : -1.)*V.Position[1]>62.);
            Touch+=V.Color[0]==3;
            Peak+=V.Color[0]>32;
            assert(!FactoryDetails::Fixture(V,Id==0));
        }
        ++Count;
    }
    assert(Touch && Peak && Count>300);
    Checked+=Count;
}

void Check(const fs::path& Root)
{
    for (int Id=0;Id<20;++Id)
    {
        const int Model=PosadkaLineup::Cars[Id].Source;
        const std::string Name=Model ? PosadkaFleet::Cabin(Model).Id : "saray";
        for (int P=8;P<=13;++P) Inspect(Root/"panels"/(Name+"_"+std::to_string(P)+".p35"),Id,P);
        std::cout<<"checked "<<Id<<" "<<Name<<std::endl;
    }
    for (const int Id:{0,1,2,3,4,5,6,18,19})
    {
        const int Model=PosadkaLineup::Cars[Id].Source;
        const std::string Name=Model ? PosadkaFleet::Cabin(Model).Id : "saray";
        Inspect(Root/"meshes"/(Name+".p35"),Id,-1);
        if (Id>=1 && Id<=6) Inspect(Root/"meshes"/(Name+".p35"),Id,-1,13.);
    }
    const char* Names[]={"wingL","wingR","doorFL","doorFR","doorRL","doorRR"};
    for (int N=0;N<6;++N) Inspect(Root/"panels"/("saray_"+std::string(Names[N])+".p35"),0,8+N);
    for (const char* Full:{"saray_tuned.p35","saray_base.p35"}) Inspect(Root/"meshes"/Full,0,-1);
}
}
int main(int argc,char** argv)
{
    Check(argc>1 ? argv[1] : "unreal/Content/PosadkaData");
    std::cout<<"FactoryDetails OK: checked "<<Checked<<" triangles\n";
}
