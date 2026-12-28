// c++ -std=c++20 -Og -pipe unreal/Tests/Caliper.cpp -o Caliper
// Caliper [unreal/Content/PosadkaData [папка для 12 правых суппортов]]
#include "../Source/PosadkaBake/Private/P35Caliper.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;
constexpr double Disc[]={16.5,16.5,13.4,16.};

Bytes Read(const fs::path& File,std::vector<FSection>& Sections)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    Bytes Data(std::istreambuf_iterator<char>(In),{});
    assert(!Parse(Data,Sections));
    return Data;
}
Bytes Pack(const FSection& S)
{
    Bytes Data{'P','3','5','M'};
    const std::uint32_t Header[]={1,1,S.Material,S.NumVertices,S.NumIndices};
    const auto P=reinterpret_cast<const std::uint8_t*>(Header);
    Data.insert(Data.end(),P,P+sizeof(Header));
    Data.insert(Data.end(),S.Vertices,S.Vertices+S.NumVertices*sizeof(FVertex));
    Data.insert(Data.end(),S.Indices,S.Indices+S.NumIndices*sizeof(std::uint32_t));
    return Data;
}

// Огибающая треугольника при вращении колеса. Нижняя оценка радиуса
// по проекции на направление середины учитывает прогиб между вершинами.
struct Sweep
{
    double MinR=100.,MaxR=0.,MinH=100.,MaxH=-100.;
    Sweep(const FVertex (&V)[3],int Side)
    {
        double X=0.,Z=0.;
        for (const auto& P:V) { X+=P.Position[0]; Z+=P.Position[2]; }
        const auto L=std::hypot(X,Z);
        for (const auto& P:V)
        {
            const auto Q=Point(P);
            MinR=std::min(MinR,L<.0001 ? 0. : (X*Q.X+Z*Q.Z)/L);
            MaxR=std::max(MaxR,std::hypot(Q.X,Q.Z));
            MinH=std::min(MinH,Q.Y*Side);
            MaxH=std::max(MaxH,Q.Y*Side);
        }
    }
};

struct Space
{
    double Radius;
    double PadClearance=10.,Brake=0.,Wheel=100.;
    void Body(const FSection& S,int Side)
    {
        assert(S.Material==1 && S.NumIndices>10000 && S.NumIndices<30000);
        double Outer=10.,Inner=10.;
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            auto At=[&](unsigned J){return S.Vertex(S.IndexAt(I+J));};
            const FVertex Tri[]={At(0),At(1),At(2)};
            const auto A=Point(Tri[0]);
            const auto N=(Point(Tri[2])-A).Cross(Point(Tri[1])-A);
            const double L=std::sqrt(N.Dot(N));
            assert(L>1.e-6);
            const Sweep T(Tri,Side);
            assert(T.MinH>=-5.601 && T.MaxH<.24 && T.MaxR<Radius+.70 && T.MinR>Radius-3.3);
            // Две губки по разные стороны диска. Выше кромки остаются
            // только скобы, пальцы фиксации и пластинчатая пружина.
            const double Gap=std::max({T.MinR-Radius,T.MinH+3.57,-4.8-T.MaxH});
            assert(Gap>.0199);
            PadClearance=std::min(PadClearance,Gap);
            if (T.MaxR<Radius)
            {
                if (T.MinH> -3.57) Outer=std::min(Outer,T.MinH+3.57);
                if (T.MaxH< -4.80) Inner=std::min(Inner,-4.8-T.MaxH);
            }
            Brake=std::max(Brake,T.MaxH-.20*(T.MinR-Radius)+10.);
            for (const auto& V:Tri)
            {
                const auto& U=V.Normal;
                assert(std::abs(std::hypot(U[0],U[1],U[2])-1.)<.0001);
                assert(N.Dot({U[0],U[1],U[2]})>.42*L);
                assert(V.UV[0]<-12.f && V.UV[1]<-12.f);
            }
        }
        assert(std::abs(Outer-.02)<1.e-4 && std::abs(Inner-.02)<1.e-4);
    }
    void Rim(const std::vector<FSection>& Parts,int Side,double Offset)
    {
        for (const auto& P:Parts) for (unsigned I=0;I<P.NumIndices;I+=3)
        {
            auto At=[&](unsigned J){return P.Vertex(P.IndexAt(I+J));};
            const FVertex Tri[]={At(0),At(1),At(2)};
            const Sweep T(Tri,Side);
            if (T.MinR>Radius+.70 || T.MaxR<Radius-3.30) continue;
            // Для любой точки треугольника H−0.20*R не меньше
            // минимального значения в его вершинах (вогнутая функция).
            for (const auto& V:Tri)
                Wheel=std::min(Wheel,Side*double(V.Position[1])-Offset-.20*(FactoryRim::Radius(V)-Radius)+10.);
        }
    }
};

void Spokes(const fs::path& Root,Space& Gap,int Size,int Side)
{
    const auto Suffix=std::string(Size ? "_s"+std::to_string(Size) : "")+(Side>0 ? "_r.p35" : "_l.p35");
    // world.json, custom.hubOffsets. Ступица у двух комплектов
    // смещается внутрь относительно плоскости обода вместе с тормозом.
    for (int Id=0;Id<23;++Id)
    {
        std::vector<FSection> Parts;
        const auto Data=Read(Root/("mod_rims_"+std::to_string(Id)+Suffix),Parts);
        Gap.Rim(Parts,Side,Id==1 ? -1.6 : Id==10 ? -3.1 : 0.);
    }
    for (bool Steel:{false,true})
    {
        const std::string Name=std::string(Steel ? "klassik" : "granit")+(Side>0 ? "_wheel_fr" : "_wheel_fl");
        std::vector<FSection> Parts,Rim,Tyre;
        const auto Data=Read(Root/(Name+".p35"),Parts);
        FRefinedSection Trim;
        assert(WheelTrim::Prepare(Name,Parts,Trim));
        std::vector<FRefinedSection> Storage;
        assert(FactoryRim::Split(Parts[0],Size,Steel,Storage,Rim,Tyre));
        Gap.Rim(Rim,Side,0.);
    }
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    const fs::path Root=(argc>1 ? fs::path(argv[1]) : "unreal/Content/PosadkaData")/"meshes";
    const fs::path Output=argc>2 ? argv[2] : "";
    if (!Output.empty())
    {
        fs::create_directories(Output);
        if (fs::equivalent(Output,Root)) return 2;
    }
    int Written=0;
    double Clearance=100.;
    for (int Size:{0,2,3})
    {
        Space Gap{Disc[Size]};
        for (int Side:{-1,1})
        {
            Spokes(Root,Gap,Size,Side);
            if (!Size) Spokes(Root,Gap,1,Side);
            for (int I=0;I<4;++I)
            {
                const auto Name="mod_caliper_"+std::to_string(I)+(Size ? "_s"+std::to_string(Size) : "")+(Side>0 ? "_r" : "_l");
                std::vector<FSection> Parts;
                const auto BytesIn=Read(Root/(Name+".p35"),Parts);
                FRefinedSection Out;
                assert(Caliper::Prepare("mod_disc_0_r",Parts,Out) && Out.Vertices.empty());
                assert(Caliper::Prepare(Name,Parts,Out) && !Out.Vertices.empty());
                const auto BytesOut=Pack(Parts.front());
                assert(!Parse(BytesOut,Parts) && Parts.size()==1);
                Gap.Body(Parts.front(),Side);
                FRefinedSection Again;
                assert(Caliper::Prepare(Name,Parts,Again) && Again.Vertices.empty());
                if (!Output.empty() && Side>0)
                {
                    std::ofstream File(Output/(Name+".p35"),std::ios::binary);
                    File.write(reinterpret_cast<const char*>(BytesOut.data()),std::streamsize(BytesOut.size()));
                    assert(File.good());
                    ++Written;
                }
            }
        }
        std::cout<<"R="<<Gap.Radius<<" cm, pad gap "<<10.*Gap.PadClearance<<" mm, wheel margin "<<10.*(Gap.Wheel-Gap.Brake)<<" mm"<<std::endl;
        assert(Gap.Wheel-Gap.Brake>.05);
        Clearance=std::min(Clearance,Gap.Wheel-Gap.Brake);
    }
    std::cout<<"Caliper OK: 24 calipers, 200 rims, min projected margin "<<10.*Clearance<<" mm, "<<Written<<" exported\n";
}
