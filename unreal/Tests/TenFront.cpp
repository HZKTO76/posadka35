#include "../Source/PosadkaBake/Private/P35Ten.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

using namespace PosadkaBake;
namespace fs=std::filesystem;

static std::vector<uint8_t> Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    assert(!Parse(Bytes,Parts));
    return Bytes;
}

using Key=std::array<float,4>;
using Points=std::map<Key,int>;

static void Check(const fs::path& Root,int Panel,Points& Links)
{
    constexpr int Id=PosadkaLineup::Ten,Source=4;
    const std::string Name=PosadkaFleet::Cabin(Source).Id;
    const auto File=Panel<0 ? Root/"meshes"/(Name+".p35") :
        Root/"panels"/(Name+"_"+std::to_string(Panel)+".p35");
    std::vector<FSection> Parts,Steering;
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Wheel=Read(Root/"meshes"/"saray_steering.p35",Steering);
        assert(SplitSteering(Source,Parts,Steering,Trimmed));
    }
    FRefinedSection Arches;
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Samara::Build(Id,Panel,Parts,Storage));
    assert(HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage));
    assert(Ten::Apply(Panel,Parts,Storage));
    int Seen=0,Fair=0;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& M=Storage[I];
        const auto Mat=Parts[I].Material;
        assert(M.Indices.size()==Parts[I].NumIndices && M.Vertices.size()==Parts[I].NumVertices);
        if (Mat!=1 && Mat!=3 && Mat!=5 && Mat!=21) continue;
        for (std::size_t J=0;J<M.Indices.size();J+=3)
        {
            const auto V=[&](int K)->const FVertex&{return M.Vertices.at(M.Indices[J+K]);};
            const auto A=Vintage::Point(V(0));
            if (A.X<97. || A.Z<54. || A.Z>90. || std::abs(A.Y)>84.) continue;
            const auto N=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
            assert(N.Dot(N)>1.e-13);
            for (int K=0;K<3;++K)
            {
                const auto& B=V(K);
                const auto& D=B.Normal;
                assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<.001);
                assert(N.Dot({D[0],D[1],D[2]})>0.);
                if (Panel==5 || Panel==6) assert((B.Position[1]>0.f)==(Panel==6));
                if (Mat==3 || Mat==5)
                    for (float UV:B.UV) assert(UV>=0.f && UV<=1.f);
                ++Seen;
                const auto& P=B.Position;
                // Блик между верхом арки и фарой не должен ломаться
                // на старом изгибе листа под швом капота.
                if (Mat==21 && P[0]>159.f && P[0]<169.f && std::abs(P[1])>76.f &&
                    P[2]>60.f && P[2]<65.9f)
                {
                    ++Fair;
                    assert(std::abs(std::abs(P[1])-TenFront::Width(P[0]))<.30);
                    assert(std::abs(D[2])<.09f && std::abs(D[1])>.98f);
                }
                Links[{float(Mat),P[0],P[1],P[2]}]+=Panel<0 ? -1 : 1;
            }
        }
    }
    assert(Seen);
    if (Panel==8 || Panel==9 || Panel<0) assert(Fair>50);
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Points Links;
    for (int Panel:{0,1,2,5,6,7,8,9,-1}) Check(Root,Panel,Links);
    // Число вхождений каждой точки в сетку передка должно совпадать
    // на целом кузове и на комплекте сменных панелей по материалам.
    for (const auto& Entry:Links) assert(Entry.second==0);
    for (int J=0;J<=40;++J)
    {
        const auto A=TenFront::HoodPoint(0.,J/40.);
        const auto B=TenFront::HoodPoint(1.,J/40.);
        assert(A.X==B.X && A.Y==-B.Y && A.Z==B.Z);
        assert(std::abs(A.Z-TenFront::HingeLine(A.X)-.32)<.0001);
        assert(std::abs(B.Y-TenFront::Width(A.X))<.0001);
    }
    for (int J=0;J<3;++J)
    {
        FRefinedSection Paint,Trim;
        assert(TenFront::Grille(J,Paint,Trim));
        for (auto* M:{&Paint,&Trim})
        {
            assert(!M->Indices.empty());
            for (std::size_t I=0;I<M->Indices.size();I+=3)
            {
                const auto V=[&](int L){return M->Vertices.at(M->Indices[I+L]);};
                const auto A=Vintage::Point(V(0));
                const auto N=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
                assert(N.Dot(N)>1.e-13);
                for (int L=0;L<3;++L)
                {
                    const auto Q=V(L);
                    const auto& D=Q.Normal;
                    assert(N.Dot({D[0],D[1],D[2]})>0.);
                }
            }
        }
    }
    std::cout<<"2110 front: "<<Links.size()<<" positions and materials checked"<<std::endl;
}
