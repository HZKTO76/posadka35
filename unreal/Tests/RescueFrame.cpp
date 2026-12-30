// One frame of the stage insert, using the same rig, lenses and props as UE.
#include "../Source/Posadka35/PosadkaRescuePose.h"
#include "../Source/Posadka35/PosadkaKasperTongue.h"
#include "../Source/Posadka35/PosadkaSoundDesk.h"
#include "../Source/Posadka35/PosadkaRescueSet.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
void Export(const fs::path& File,const PosadkaStory::Handset::Mesh& M)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    const uint32_t Header[]={0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),sizeof(M.Vertices[0])*M.Vertices.size());
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),sizeof(M.Indices[0])*M.Indices.size());
}
}

int main(int argc,char** argv)
{
    using namespace PosadkaStory::Rescue;
    using namespace PosadkaStory::SoundDesk;
    if (argc!=5) return 2;
    const fs::path Folder=argv[2];
    fs::create_directories(Folder);
    const double T=std::stod(argv[3]);
    const bool Called=std::stoi(argv[4])!=0;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    PosadkaRig::Model Rig;
    if (!Rig.Load(Bytes.data(),Bytes.size())) return 3;

    PosadkaKasper::FitTongue(Rig);
    std::ofstream Out(Folder/"kasper.bin",std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    Out.write("WALK",4);
    float Bones[27*12]{};
    const float Blink=Pose(Rig,Bones,T,Called);
    const auto Reaction=Expression::At(T,Called);
    PosadkaRig::Transform Head;
    std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
    for (int I=0;I<PosadkaRig::LayerCount;++I)
    {
        const auto& Part=Rig.Parts[I];
        PosadkaRig::Skin(Part,Bones,Blink,[&](size_t K,Vec P,Vec N,Vec)
        {
            if (I==PosadkaRig::Face || I==PosadkaRig::Teeth || I==PosadkaRig::Hair)
                Reaction.Apply(Part.Rest[K],P,I==PosadkaRig::Face,Head);
            if (!P.Valid(255.f) || std::abs(N.Size2()-1.f)>1.e-4f) throw std::runtime_error("skin");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    Export(Folder/"slide.p35",BuildMoving(Slide(T)));
    Export(Folder/"desk.p35",BuildStatic());
    Export(Folder/"wings.p35",Wings());
    const auto Shot=Camera(T,Called);
    std::ofstream Text(Folder/"camera.csv");
    Text.exceptions(std::ios::failbit|std::ios::badbit);
    auto Position=[&](Vec V){Text<<V.X<<','<<V.Y<<','<<V.Z<<',';};
    Position(Shot.Eye); Position(Shot.Aim); Position(Fader);
    Text<<Shot.Fov<<','<<Shot.Cut<<'\n';
    for (const auto& L:Lamps)
    {
        Position({L.X,L.Y,L.Z}); Position({L.AimX,L.AimY,L.AimZ});
        Text<<L.Lumens<<','<<L.Width<<','<<L.Height<<','<<L.Range<<','
            <<L.R<<','<<L.G<<','<<L.B<<','<<int(L.Shadow)<<'\n';
    }
}
