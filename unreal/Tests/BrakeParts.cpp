// Сетки тюнинга в состоянии после подготовки командлетом PosadkaBake.
// Из unreal/ — BrakeParts Content/PosadkaData/meshes Saved/BrakeFit/tuned
#include "../Source/PosadkaBake/Private/P35Rotor.h"
#include "../Source/PosadkaBake/Private/P35Caliper.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

int main(int Argc,char** Argv)
try
{
    if (Argc!=3) return 2;
    namespace fs=std::filesystem;
    using namespace PosadkaBake;
    const fs::path Out=Argv[2];
    fs::create_directories(Out);
    unsigned Rotors=0,Castings=0;
    for (auto& Entry:fs::directory_iterator(Argv[1]))
    {
        const auto File=Entry.path();
        const auto Name=File.stem().string();
        const bool Disc=Name.starts_with("mod_disc_");
        if (File.extension()!=".p35" || !(Disc || Name.starts_with("mod_caliper_"))) continue;
        std::ifstream Stream(File,std::ios::binary);
        std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(Stream),{}};
        std::vector<FSection> Parts;
        FRefinedSection Surface;
        if (Parse(Bytes,Parts) || Parts.size()!=1 ||
            !(Disc ? Rotor::Prepare(Name,Parts,Surface) : Caliper::Prepare(Name,Parts,Surface)) ||
            Surface.Vertices.empty() || Surface.Indices.empty())
            throw std::runtime_error(Name+": bake failed");
        const auto& S=Parts.front();
        const std::uint32_t Header[]={1,1,S.Material,S.NumVertices,S.NumIndices};
        std::ofstream Save(Out/File.filename(),std::ios::binary);
        Save.write("P35M",4);
        Save.write(reinterpret_cast<const char*>(Header),sizeof(Header));
        Save.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Save.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*sizeof(std::uint32_t));
        Save.close();
        if (!Save) throw std::runtime_error(Name+": write failed");
        ++(Disc ? Rotors : Castings);
    }
    std::cout<<Rotors<<" rotors, "<<Castings<<" calipers\n";
    return Rotors==24 && Castings==24 ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
