// Отделение руля в памяти. ./Steering unreal/Content/PosadkaData/meshes
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using namespace PosadkaBake;
using PosadkaFleet::Cabin;
using Bytes=std::vector<std::uint8_t>;
using Mesh=std::vector<FSection>;

static Bytes Load(const std::string& File,Mesh& Sections)
{
    std::ifstream Input(File,std::ios::binary|std::ios::ate);
    assert(Input);
    Bytes Raw(static_cast<std::size_t>(Input.tellg()));
    Input.seekg(0);
    assert(Input.read(reinterpret_cast<char*>(Raw.data()),Raw.size()));
    assert(!Parse(Raw,Sections));
    return Raw;
}

int main(int ArgC,char** ArgV)
{
    const std::string Root=ArgC==2 ? ArgV[1] : "unreal/Content/PosadkaData/meshes";
    Mesh Reference;
    const auto WheelBytes=Load(Root+"/saray_steering.p35",Reference);
    assert(Reference.size()==1 && Reference.front().NumIndices==9360);
    const auto& Wheel=Reference.front();
    constexpr std::uint32_t Count=PosadkaFleet::SteeringVertices;
    static_assert(Count==9360);
    for (const auto* Key:{"","saray","saray_base","saray_steering","driver_klin","klin_wheel_fl"})
        assert(!PosadkaFleet::SplitIndex(Key));
    double Error=0.;
    for (int Model=0;Model<7;++Model)
    {
        const auto& Layout=Cabin(Model);
        const std::string Id=Model ? Layout.Id : "saray";
        Mesh Source;
        const auto Raw=Load(Root+"/"+Id+".p35",Source);
        assert(PosadkaFleet::SplitIndex(Id)==Model && Source.size()>1 && Source[1].Material==1);
        const auto& S=Source[1];
        const std::uint32_t Begin=Layout.SteeringFirst;
        assert(Begin+Count<=S.NumVertices);
        const auto& Base=Cabin(0).Pivot;
        const double Shift[]={Layout.Pivot.X-Base.X,Layout.Pivot.Y-Base.Y,Layout.Pivot.Z-Base.Z};
        for (std::uint32_t I=0; I<Count; ++I)
        {
            const auto A=S.Vertex(Begin+I), B=Wheel.Vertex(I);
            for (int K=0;K<3;++K)
                Error=std::max(Error,std::abs(double(A.Position[K])-B.Position[K]-Shift[K]));
            assert(S.IndexAt(Begin+I)==Begin+Wheel.IndexAt(I));
        }
        assert(Error<.00002);
        Bytes Storage;
        Mesh Result=Source;
        if (!Model)
        {
            assert(!SplitSteering(Model,Result,Reference,Storage));
            continue;
        }
        // Сдвинутый блок, испорченные координаты, атрибуты и индексы не вырезаем.
        for (const auto* Pointer:{S.Vertices+sizeof(FVertex)*Begin,S.Vertices+sizeof(FVertex)*Begin+32,
                                 S.Vertices+sizeof(FVertex)*(Begin+Count-1),S.Indices+sizeof(std::uint32_t)*Begin})
        {
            Bytes Bad=Raw;
            Bad[static_cast<std::size_t>(Pointer-Raw.data())+2]^=1;
            Mesh Changed;
            if (!Parse(Bad,Changed))
                assert(!SplitSteering(Model,Changed,Reference,Storage) && Storage.empty());
        }
        assert(!SplitSteering(Model==6 ? 1 : Model+1,Result,Reference,Storage));
        assert(SplitSteering(Model,Result,Reference,Storage));
        const auto& Out=Result[1];
        assert(Out.NumVertices+Count==S.NumVertices && Out.NumIndices+Count==S.NumIndices);
        assert(Out.NumVertices*sizeof(FVertex)==Storage.size());
        assert(!std::memcmp(Out.Vertices,S.Vertices,Begin*sizeof(FVertex)));
        assert(!std::memcmp(Out.Vertices+Begin*sizeof(FVertex),S.Vertices+(Begin+Count)*sizeof(FVertex),
                           (Out.NumVertices-Begin)*sizeof(FVertex)));
        for (std::uint32_t J=0;J<Out.NumIndices;++J) assert(Out.IndexAt(J)==J);
        for (std::size_t I=0;I<Result.size();++I)
        {
            assert(Result[I].Material==Source[I].Material);
            if (I!=1) assert(Result[I].Vertices==Source[I].Vertices && Result[I].Indices==Source[I].Indices);
        }
        assert(!SplitSteering(Model,Result,Reference,Storage));
        std::cout<<Id<<" "<<S.NumIndices/3<<" -> "<<Out.NumIndices/3<<"+3120 triangles\n";
    }
    std::cout<<"Steering OK: six bodies, maximal position error "<<Error<<" cm\n";
}
