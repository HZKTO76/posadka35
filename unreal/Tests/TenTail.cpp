// ВАЗ-21102. Проверка на исходных панелях и цельном автомобиле из PosadkaData.
#include "../Source/PosadkaBake/Private/P35Ten.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace PosadkaBake;
namespace
{
using Vintage::Point;
void Check(const FRefinedSection& M)
{
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J)->const FVertex&{return M.Vertices.at(M.Indices[I+J]);};
        const auto A=Point(At(0)),N=(Point(At(2))-A).Cross(Point(At(1))-A);
        assert(N.Dot(N)>1.e-18);
        for (int J=0;J<3;++J)
        {
            const auto& D=At(J).Normal;
            assert(N.Dot({D[0],D[1],D[2]})>0.);
        }
    }
}

void Shoulders(const FRefinedSection& M)
{
    // На общей образующей донорская боковина и новая часть крыла
    // должны давать один блик, несмотря на разные шаги сеток.
    unsigned Count[2]{};
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (std::abs(X-TenBoot::Axis)>.001 || std::abs(Y)<72. || Z<55.619 || Z>95.161) continue;
        bool OnEdge=false;
        for (int K=1;K<18;++K)
        {
            const auto A=TenBoot::Border(K),B=TenBoot::Border(K+1.);
            if (Z>A.Z+.0001 || Z<B.Z-.0001) continue;
            const double Expected=std::lerp(A.Y,B.Y,(Z-A.Z)/(B.Z-A.Z));
            assert(std::abs(std::abs(Y)-Expected)<.0002);
            OnEdge=true;
        }
        assert(OnEdge);
        assert(Y*V.Normal[1]>56.);
        for (const auto& Q:M.Vertices)
        {
            if (std::abs(X-Q.Position[0])>.001 || std::abs(Y-Q.Position[1])>.06 ||
                std::abs(Z-Q.Position[2])>.08) continue;
            const auto& A=V.Normal;
            const auto& B=Q.Normal;
            assert(A[0]*B[0]+A[1]*B[1]+A[2]*B[2]>.995f);
        }
        ++Count[Y>0.];
    }
    assert(Count[0]>=18 && Count[1]>=18);
}

void BehindGlass(const FRefinedSection& Cover,Coachwork::V3 P)
{
    for (std::size_t I=0;I<Cover.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Point(Cover.Vertices.at(Cover.Indices[I+J]));};
        const auto A=At(0);
        if (A.X>0. || A.Y*P.Y<0.) continue;
        const auto B=At(1)-A,C=At(2)-A,D=P-A;
        const double Det=B.Y*C.Z-C.Y*B.Z;
        assert(std::abs(Det)>1.e-6);
        const double U=(D.Y*C.Z-D.Z*C.Y)/Det,V=(B.Y*D.Z-B.Z*D.Y)/Det;
        if (U<0. || V<0. || U+V>1.) continue;
        const double Gap=D.X-U*B.X-V*C.X;
        assert(Gap>.025 && Gap<.92);
        return;
    }
    assert(false);
}

std::vector<uint8_t> Load(const std::filesystem::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    assert(!Parse(Bytes,Parts));
    return Bytes;
}

void Panel(const std::filesystem::path& Root,int N)
{
    const auto File=N<0 ? Root/"meshes"/"partner.p35" : Root/"panels"/("partner_"+std::to_string(N)+".p35");
    std::vector<FSection> Parts;
    const auto Bytes=Load(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (N<0)
    {
        std::vector<FSection> Column;
        const auto Wheel=Load(Root/"meshes"/"saray_steering.p35",Column);
        assert(SplitSteering(4,Parts,Column,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!N) assert(FactoryBrake::Split(4,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(4,Parts,Fitted);
    assert(Arch::Fit(4,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(4)));
    assert(Coachwork::Dress(4,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(4,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(4,Parts,Storage));
    assert(Samara::Build(14,N,Parts,Storage));
    assert(HeatedGlass::Build(14,N,2001,Parts,Storage));
    assert(Ten::Apply(N,Parts,Storage));
    unsigned Red=0,Clear=0;
    const FRefinedSection* Cover=nullptr;
    const FRefinedSection* Lights=nullptr;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& M=Storage[I];
        const auto P=Parts[I];
        if (P.Material!=21 && P.Material!=4 && P.Material!=1 && P.Material!=5) continue;
        assert(M.View(P.Material).NumVertices==P.NumVertices);
        if (N==14 && P.Material==21) assert(M.Indices.size()==3*7128);
        if (N<=0 && P.Material==21) Shoulders(M);
        if (P.Material==5)
        {
            Cover=&M;
            for (const auto& V:M.Vertices) if (V.Position[0]<0.f) ++Clear;
        }
        Check(M);
        if (P.Material==4)
        {
            Red+=P.NumVertices;
            Lights=&M;
            double W=0.,Y=0.,Z=0.;
            for (std::size_t K=0;K<M.Indices.size();K+=3)
            {
                const auto At=[&](int J){return Point(M.Vertices.at(M.Indices[K+J]));};
                const auto A=At(0),B=At(1),C=At(2),D=(B-A).Cross(C-A);
                const double Area=std::sqrt(D.Dot(D));
                W+=Area; Y+=std::abs(A.Y+B.Y+C.Y)*Area/3.; Z+=(A.Z+B.Z+C.Z)*Area/3.;
            }
            assert(W>0. && std::abs(Y/W-69.19)<.05 && std::abs(Z/W-61.)<.05);
            std::cout<<"2110 panel "<<N<<" MI4 |Y| "<<Y/W<<" Z "<<Z/W<<std::endl;
        }
    }
    assert(Red==(N==14 ? 0u : 1862u));
    assert(Clear==(N==14 ? 0u : 1978u));
    if (Lights)
    {
        assert(Cover);
        for (const auto& V:Lights->Vertices) BehindGlass(*Cover,Point(V));
    }
}
}
int main(int argc,char** argv)
{
    for (int N:{0,14,-1}) Panel(argc>1 ? argv[1] : "unreal/Content/PosadkaData",N);
}
