// c++ -std=c++20 -O2 unreal/Tests/Roof.cpp -o /tmp/roof && /tmp/roof
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaBake;
using Coachwork::V3;
namespace fs=std::filesystem;

// Через каждую точку открытого торца проводим луч вверх. Металл
// крыла или пятой двери должен перекрыть его даже со стороны стекла.
void CheckEnds(const fs::path& Base,int Model)
{
    std::map<Arch::Point,V3> Tips;
    struct Triangle { V3 A,U,V; };
    std::vector<Triangle> Panels;
    for (int Piece:{0,14})
    {
        std::ifstream In(Base.string()+"_"+std::to_string(Piece)+".p35",std::ios::binary);
        const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
        std::vector<FSection> Sections;
        assert(!Parse(Bytes,Sections));
        std::vector<std::vector<FVertex>> Storage;
        Coachwork::SeatRails(Model,Sections,Storage);
        for (const auto& S:Sections) if (S.Material==unsigned(17+Model))
        {
            const auto Shaped=[&](FVertex B)
            {
                assert(Coachwork::Shape(Model,B));
                return V3{B.Position[0],B.Position[1],B.Position[2]};
            };
            std::vector<std::uint32_t> Indices;
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                bool Upper=false,Lower=false;
                for (int J=0;J<3;++J)
                {
                    const auto B=S.Vertex(S.IndexAt(I+J));
                    if (B.Position[0]>-60 || std::abs(B.Position[1])<48) continue;
                    Upper|=std::abs(B.UV[0]-13./14.)<.0001 && B.Position[2]>116;
                    Lower|=B.UV[0]==1 && B.Position[2]<101;
                }
                for (int J=0;J<3;++J)
                {
                    const auto Index=S.IndexAt(I+J);
                    const auto B=S.Vertex(Index);
                    if (!Upper || !Lower) Indices.push_back(Index);
                    else if (B.UV[0]==1) Tips.emplace(Arch::Key(B),Shaped(B));
                }
            }
            auto Skin=S;
            Skin.NumIndices=unsigned(Indices.size());
            Skin.Indices=reinterpret_cast<const std::uint8_t*>(Indices.data());
            FRefinedSection Refined;
            assert(Refinement::Divide(Skin,Refined,640*1024,3*512*1024,6.,Arch::Detail(Model)));
            for (unsigned I=0;I<Refined.Indices.size();I+=3)
            {
                const auto Vertex=[&](int J){return Refined.Vertices[Refined.Indices[I+J]];};
                const auto P=Vertex(0);
                if (P.Position[0]>-150 || P.Position[2]<80 || std::abs(P.Position[1])<50) continue;
                const auto A=Shaped(P);
                Panels.push_back({A,Shaped(Vertex(1))-A,Shaped(Vertex(2))-A});
            }
        }
    }
    assert(Tips.size()==24);
    for (const auto& [Key,P]:Tips)
    {
        bool Covered=false;
        for (auto [A,U,V]:Panels)
        {
            const auto D=U.Cross(V).Z;
            if (std::abs(D)<1.e-8) continue;
            const double I=(P-A).Cross(V).Z/D,J=U.Cross(P-A).Z/D;
            if (I<0 || J<0 || I+J>1) continue;
            const double Height=A.Z+I*U.Z+J*V.Z-P.Z;
            if (Height>.4 && Height<16.) { Covered=true; break; }
        }
        assert(Covered);
    }
}

double Check(const fs::path& Path,int Model)
{
    std::ifstream In(Path,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    std::vector<FSection> Sections;
    assert(!Parse(Data,Sections));
    const auto Before=Sections;
    std::vector<std::vector<FVertex>> Storage;
    Coachwork::SeatRails(Model,Sections,Storage);
    // Один и тот же шов с обеих сторон от капота до заднего стекла.
    V3 Seam[2][13]{};
    double Worst=1;
    unsigned Rails=0,Crown=0;
    for (unsigned K=0;K<Sections.size();++K)
    {
        if (Storage[K].empty()) continue;
        const auto& S=Sections[K];
        const auto& Raw=Before[K];
        for(unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            if (V.Position[2]<125 || std::abs(V.Position[1])<48 || V.UV[1]!=0) continue;
            const int J=int(std::round(V.UV[0]*14.));
            if (J<1 || J>13 || std::abs(J-V.UV[0]*14.)>.0005) continue;
            const int Side=V.Position[1]<0;
            auto& N=Seam[Side][J-1];
            const V3 Direction{V.Normal[0],V.Normal[1],V.Normal[2]};
            if (N.Dot(N)>0) assert(N.Dot(Direction)>.99999);
            N=Direction;
        }
        // Проверяем обращённые наружу лист и профиль, в том числе
        // в уже разбитой сетке сменного кузова универсала.
        std::vector<FVertex> Probe(S.NumVertices);
        std::memcpy(Probe.data(),Raw.Vertices,Probe.size()*sizeof(FVertex));
        if (!Roof::Fit(Raw,Probe,!Model)) continue;
        for(unsigned I=0;I<S.NumIndices;I+=3)
        {
            bool Fitted=false;
            V3 Points[3],Normals[3];
            for(unsigned J=0;J<3;++J)
            {
                const auto Index=S.IndexAt(I+J);
                const auto V=S.Vertex(Index),Old=Raw.Vertex(Index);
                Fitted|=std::memcmp(&Old,&Probe[Index],sizeof(FVertex))!=0;
                Points[J]={V.Position[0],V.Position[1],V.Position[2]};
                Normals[J]={V.Normal[0],V.Normal[1],V.Normal[2]};
            }
            if (!Fitted) continue;
            const auto Face=(Points[2]-Points[0]).Cross(Points[1]-Points[0]);
            for (auto N:Normals) assert(Face.Dot(N)>1.e-8);
            const auto Index=S.IndexAt(I+1);
            if (std::memcmp(Raw.Vertex(Index).UV,S.Vertex(Index).UV,2*sizeof(float)))
            {
                ++Crown;
                for (int J=0;J<3;++J)
                {
                    assert(Normals[J].Z>.5);
                    assert(Points[J].Z>Coachwork::Profiles[Model].Height-3.5);
                }
            }
            else ++Rails;
        }
    }
    assert(Crown==unsigned((Model ? 20 : 48)*24*2));
    assert(Rails>=2*14*12*2);
    for (int J=0;J<13;++J)
    {
        const auto A=Seam[0][J],B=Seam[1][J];
        assert(std::abs(A.Dot(A)-1)<.0001 && std::abs(B.Dot(B)-1)<.0001);
        assert(std::abs(A.X-B.X)+std::abs(A.Y+B.Y)+std::abs(A.Z-B.Z)<.001);
        if (J) Worst=std::min(Worst,A.Dot(Seam[0][J-1]));
    }
    return std::acos(std::clamp(Worst,-1.,1.))*180./std::numbers::pi;
}
}
int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    double Worst=0;
    auto Test=[&](const fs::path& Path,int Model)
    {
        Worst=std::max(Worst,Check(Path,Model));
    };
    const char* Models[]={"saray","klassik","klin","torp","partner","granit","dps"};
    for (int I=0;I<7;++I)
    {
        const std::string Name=Models[I];
        Test(Root/"panels"/(Name+"_0.p35"),I);
        Test(Root/"meshes"/(Name+".p35"),I);
        if (I==2 || I==3) CheckEnds(Root/"panels"/Name,I);
    }
    Test(Root/"panels/saray_base.p35",0);
    Test(Root/"meshes/saray_base.p35",0);
    Test(Root/"meshes/saray_tuned.p35",0);
    std::cout<<"Roof: 17 meshes, maximum step along moulding "<<Worst<<" deg"<<std::endl;
    assert(Worst<45.);
}
