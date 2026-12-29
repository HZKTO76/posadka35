#include "P35Pitch.h"
#include "StadiumIO.h"

int main(int Argc,char** Argv)
{
    using namespace StadiumTests;
    const fs::path Root=Argc>1 ? Argv[1] : "Content/PosadkaData/meshes";
    const fs::path Out=Argc>2 ? Argv[2] : "Saved/PitchFinal/After";
    const auto FileName=Root/"city_66.p35";
    const auto Result=Out/"city_66.p35";
    Check(fs::weakly_canonical(FileName)!=fs::weakly_canonical(Result));
    auto Bytes=Load(FileName);
    Mesh Base;
    Check(!Parse(Bytes,Base));
    auto Parts=Base;
    Pitch::Storage Data;
    Check(Pitch::Prepare("city_66",Bytes,Parts,Data));
    Check(Parts.size()==Base.size() && Data.Vertices.size()==2748 && Data.Indices.size()==5075*3);
    for(size_t I=0;I<Base.size();++I)
        if(Base[I].Material!=1)
            Check(Parts[I].Vertices==Base[I].Vertices && Parts[I].Indices==Base[I].Indices &&
                  Parts[I].NumIndices==Base[I].NumIndices && Parts[I].NumVertices==Base[I].NumVertices &&
                  Parts[I].Material==Base[I].Material);
    Pitch::Storage Bad;
    Check(!Pitch::Prepare("city_66",Bytes,Parts,Bad));
    Check(!Pitch::Prepare("city_67",Bytes,Base,Bad));
    Check(!Pitch::Prepare("city_66",{},Base,Bad));
    auto Wrong=Base;
    Wrong.front().NumVertices--;
    Check(!Pitch::Prepare("city_66",Bytes,Wrong,Bad));
    Bytes[static_cast<size_t>(Base.back().Vertices-Bytes.data())+3]^=1;
    Check(!Pitch::Prepare("city_66",Bytes,Base,Bad));
    Bytes[static_cast<size_t>(Base.back().Vertices-Bytes.data())+3]^=1;
    Save(Result,Parts);
    std::cout << "14 sections intact, pitch 440 / 200 -> " << Data.Vertices.size() << " / "
              << Data.Indices.size()/3 << ", 5 invalid inputs rejected\n";
}
