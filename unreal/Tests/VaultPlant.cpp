// №93. Долгая опора на мосту. Измеряем путь одной и той же точки протектора
// за всё касание и просвет под носком при каждом переносе. Размеры в сантиметрах.
#include "PosadkaSurfPose.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace
{
using PosadkaRig::Vec;

template<class T> void Load(T& Asset,const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    assert(File && Asset.Load(Bytes.data(),Bytes.size()));
}

struct Stats
{
    int Supports=0,Steps=0;
    double Path=0.,Longest=0.,Drift=0.,Under=0.,Gap=0.,Stance=0.;
    double LowToe=1.e6,HighToe=0.;
};

// Порог 8 мм совпадает с VaultStep. Короткие касания края при перекате
// исключаем из статистики смещения, но учитываем при проверке высоты.
struct Contact
{
    const PosadkaRig::Vertex* Skin;
    Vec First{},Last{};
    int Frames=0;
    double Path=0.,Drift=0.;
    void End(Stats& A,int Hz)
    {
        if ((Frames-1)*1000>=150*Hz)
        {
            ++A.Supports;
            A.Path+=Path;
            A.Longest=std::max(A.Longest,Path);
            A.Drift=std::max(A.Drift,Drift);
        }
        Path=Drift=0.;Frames=0;
    }
    void Sample(Stats& A,int Hz,Vec P)
    {
        if (P.Z>.8f)
        {
            if (Frames) End(A,Hz);
            return;
        }
        const auto Distance=[&](Vec Q){return std::hypot(double(P.X-Q.X),double(P.Y-Q.Y));};
        if (Frames)
        {
            Path+=Distance(Last);
            Drift=std::max(Drift,Distance(First));
        }
        else First=P;
        Last=P;
        ++Frames;
    }
};

void Check(const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,int Hz,int Ending,bool U,bool Beat,bool Before)
{
    std::vector<Contact> Track;
    for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
        if (V.P.Y<=.125f) Track.push_back({&V});
    assert(!Track.empty());
    PosadkaSummit::Take V;
    V.Now=PosadkaSummit::Phase::Wave;
    V.Pick=2;V.WaveEnding=Ending;V.Pass=true;V.Clock=31.72;
    Stats A;
    double Peak[2]{};
    const double Jump=U ? 5.11:4.34;
    for (int I=0;I<=int((Jump-.55)*Hz);++I)
    {
        if (V.T>=1.16)
        {
            float B[27*12]{};
            PosadkaSurf::Pose(V,U,Gait,Rig,B);
            const auto M=PosadkaSurf::Where(V,U);
            double Sole[2]{1.e6,1.e6},Toe[2]{1.e6,1.e6};
            for (auto& C:Track)
            {
                const auto& Skin=*C.Skin;
                const auto P=PosadkaTerms::Players::Place(M,PosadkaRig::Bone(B,Skin).Point(Skin.P));
                assert(std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z));
                const int J=Skin.P.X<0.f;
                Sole[J]=std::min(Sole[J],double(P.Z));
                // В исходной сетке носок находится впереди голеностопа, вдоль +Z.
                if (Skin.P.Z>=.16f) Toe[J]=std::min(Toe[J],double(P.Z));
                C.Sample(A,Hz,P);
            }
            const auto Low=std::min(Sole[0],Sole[1]);
            A.Under=std::max(A.Under,-Low);
            A.Gap=std::max(A.Gap,Low);
            // Первую ногу у героев меняет направление поворота. Для контроля
            // опорной стороны используем номер шага, для маха — только геометрию.
            const PosadkaSurf::Motion::Route R(V,U);
            const int Stance=(int(R.N)+int(!U))%2;
            A.Stance=std::max(A.Stance,Sole[Stance]);
            for (int J:{0,1})
            {
                assert(Toe[J]<1.e6);
                if (Sole[J]>1.5) Peak[J]=std::max(Peak[J],Toe[J]);
                else if (Peak[J]>0.)
                {
                    if (!Before) assert(J==(A.Steps+int(U))%2);
                    ++A.Steps;
                    A.LowToe=std::min(A.LowToe,Peak[J]);
                    A.HighToe=std::max(A.HighToe,Peak[J]);
                    Peak[J]=0.;
                }
            }
        }
        assert(!V.Advance(1./Hz,0,Beat && V.OnWaveBeat(),false));
    }
    for (auto& C:Track) C.End(A,Hz);
    assert(V.Rhythm==Beat && A.Supports>0 && A.Steps>0);
    std::printf("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.5f,%.5f,%.4f,%d,%.3f,%.3f\n",
        Hz,Ending,U,Beat,A.Supports,A.Path/A.Supports,A.Longest,A.Drift,A.Under,A.Gap,A.Stance,
        A.Steps,A.LowToe,A.HighToe);
    std::fflush(stdout);
    if (Before) return;
    assert(A.Supports>=(U ? 700:440));
    assert(A.Path/A.Supports<.005 && A.Longest<.015 && A.Drift<.015);
    assert(A.Under<.001 && A.Gap<.001 && A.Stance<.001);
    assert(A.Steps==(U ? 6:4) && Peak[0]==0. && Peak[1]==0.);
    assert(A.LowToe>11. && A.HighToe<14.3);
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--baseline")) return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig[0]);BridgeRig(Rig[1]);
    std::puts("hz,ending,utug,beat,contacts_150ms,mean_path_cm,max_path_cm,max_drift_cm,"
              "under_cm,gap_cm,stance_gap_cm,steps,min_toe_peak_cm,max_toe_peak_cm");
    for (int Hz:{30,60,120}) for (int Ending:{5,6,7}) for (bool U:{false,true}) for (bool Beat:{false,true})
        Check(Gait,Rig[U],Hz,Ending,U,Beat,argc==4);
}
