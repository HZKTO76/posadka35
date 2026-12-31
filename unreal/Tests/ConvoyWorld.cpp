// Акторы, свет и секции UE подменены стендом WestWorld. Исполняем игровой код.
#include "ConvoyObjects.inl"
#include "PosadkaSoundcheckSound.h"
#include "ConvoyDub.h"
#include <fstream>
#include <filesystem>
#include "PosadkaConvoyTraffic.h"
#include "PosadkaSoundcheckVan.h"

struct APosadkaMode
{
    UWorld Scene;
    UWorld* GetWorld(){return &Scene;}
    AActor Player,*Car=&Player,*SoundVan=nullptr;
    bool Walker=false;
    PosadkaConvoy::Trip Convoy;
    PosadkaConvoy::Order ConvoyOrder;
    PosadkaChapters::Rehearsal Chapters;
    TArray<UProceduralMeshComponent*> SoundParts;
    TArray<UPointLightComponent*> SoundLamps;
    PosadkaTraffic::Flow Traffic;
    struct {std::array<PosadkaTraffic::Agent,2> Units{};} Pursuit;
    void ClearConvoy();
    bool ConvoyPresent() const;
    double ConvoyClear() const;
    void UpdateConvoy();
    APosadkaMode()
    {
        Chapters.Book.Page=47;
        const auto Q=PosadkaConvoy::Road::Ready;
        Player.Location={100.*Q.X,100.*Q.Y,0.};
    }
};
#include "ConvoyWorld.inl"

int main(int argc,char** argv)
{
    std::ofstream Poses;
    assert(argc<=2);
    if (argc==2)
    {
        const std::filesystem::path Out=argv[1];
        Poses.open(Out/"convoy-cuts.csv");
        Poses<<"tick,doors_deg,hazard_lm,mic_x,mic_z,visible\n";
        std::ofstream Audio(Out/"convoy.s16",std::ios::binary);
        namespace A=PosadkaSoundcheck::Foley;
        std::ofstream Lines(Out/"convoy-spoken.txt");
        for (auto E:{A::Event::Breakdown,A::Event::Rescue})
        {
            namespace D=PosadkaConvoy::Dialogue;
            bool Used=false;
            const auto Wave=D::Play(E,1,false,Used);
            if (const auto* Intro=D::Intro(E))
                Lines<<(D::Load(*Intro).empty() ? "":Intro->Text)<<'\n';
            Lines<<(Used ? D::Reply(E,1,false):D::Find(E))->Text<<'\n';
            Audio.write(reinterpret_cast<const char*>(Wave.data()),Wave.size()*sizeof(Wave[0]));
        }
        assert(Audio && Poses && Lines);
    }
    namespace C=PosadkaConvoy;
    for (int Case=-1;Case<=C::Total;++Case)
    {
        APosadkaMode M;
        M.Scene.FailMesh=Case;M.Scene.FailSpawn=!Case;MissingGlass=Case<0;
        M.UpdateConvoy();
        assert(!M.ConvoyPresent() && !M.Scene.Live() && M.SoundParts.empty());
        MissingGlass=false;M.Scene.FailMesh=-1;M.Scene.FailSpawn=false;
        M.UpdateConvoy();
        assert(M.ConvoyPresent() && M.Scene.Live()==1);
        M.SoundParts[1]->Alive=false;M.UpdateConvoy();assert(!M.Scene.Live());
        M.UpdateConvoy();assert(M.ConvoyPresent());
        M.ClearConvoy();M.ClearConvoy();assert(!M.Scene.Live());
    }
    APosadkaMode M;
    auto& V=M.Convoy;
    const auto Park=M.Player.Location;
    const auto Start=C::Place(0.);
    M.Player.Location={Start.X*100.,Start.Y*100.,0.};
    M.UpdateConvoy();assert(!M.ConvoyPresent());
    M.Player.Location=Park;
    M.UpdateConvoy();assert(M.ConvoyPresent());
    auto& A=*M.SoundVan;
    assert(A.Shell.Registered && A.Shell.Query && A.Shell.Blocks && !A.Shell.Overlap);
    assert(M.SoundParts[C::Pane]->Pane && !M.SoundParts[C::Rope]->Visible);
    const auto Test=C::Place(14.);
    auto& Unit=M.Pursuit.Units[0];Unit.Path=0;Unit.Car={Test.X,Test.Y,Test.Yaw};
    assert(M.ConvoyClear()<10. && M.ConvoyClear()>6.);
    Unit.Path=-1;
    assert(M.ConvoyClear()>20.);
    std::puts("hz,poses,amber_frames,mic_visible,door_deg,hitch_frames,van_parts,triangles");
    for (int Hz:{30,60,120})
    {
        int Blink=0,Visible=0,Tied=0;
        double Max=0.;
        for (int I=0;I<Hz*12;++I)
        {
            const double T=double(I)/Hz;
            if (I<4*Hz)
            {
                V.Resume(C::Leg::Pass);V.Sound(C::Cue::Breakdown);V.Clock=V.T=T;
            }
            else if (I<8*Hz)
            {
                V.Resume(C::Leg::Finish);V.Sound(C::Cue::Rescue);V.Clock=V.T=T-4.;
                M.ConvoyOrder.Pick=1;
            }
            else
            {
                V.Resume(C::Leg::Haul);V.Sound(C::Cue::Crew);V.Clock=V.T=T-8.;
                M.ConvoyOrder.Pick=3;
            }
            const auto P=C::Place(V.At+(I>=8*Hz ? 9.:-9.));
            M.Player.Location={100.*P.X,100.*P.Y,100.*P.Z};
            M.Player.Home.At=M.Player.Location;
            M.Player.Home.Angle.Yaw=FMath::RadiansToDegrees(P.Yaw);
            M.UpdateConvoy();
            assert(M.ConvoyPresent() && M.Scene.Live()==1);
            const auto& L=*M.SoundParts[C::DoorLeft];
            assert(L.Angle.Yaw==-M.SoundParts[C::DoorRight]->Angle.Yaw);
            Max=std::max(Max,L.Angle.Yaw);
            if (argc==2 && Hz==120 && I<8*Hz)
            {
                const auto* Mic=M.SoundParts[C::Mic];
                Poses<<I<<','<<L.Angle.Yaw<<','<<A.Lamps[0].Power<<','<<Mic->At.X<<','<<Mic->At.Z<<','<<Mic->Visible<<'\n';
            }
            if (I<4*Hz && A.Lamps[0].Power>0.) ++Blink;
            if (I>=4*Hz && I<8*Hz && M.SoundParts[C::Mic]->Visible) ++Visible;
            if (M.SoundParts[C::Rope]->Visible)
            {
                ++Tied;
                const double Extent=M.SoundParts[C::Rope]->Scale.X;
                assert(T>=10.1 && Extent>4.6 && Extent<5.);
            }
        }
        assert(std::abs(Blink-1.2*Hz)<=2 && Max==98. && std::abs(Visible-2.1*Hz)<=1 && std::abs(Tied-1.9*Hz)<=1);
        int N=0;
        for (const auto* Q:M.SoundParts) N+=int(Q->Triangles);
        std::printf("%d,%d,%d,%d,%.2f,%d,%d,%d\n",Hz,Hz*12,Blink,Visible,Max,Tied,M.SoundParts.Num(),N);
    }
    M.Chapters.Book.Page=48;
    A.Location=A.Home.At;
    M.UpdateConvoy();assert(M.ConvoyPresent());
    M.Player.Location=Park;M.UpdateConvoy();assert(!M.ConvoyPresent() && !M.Scene.Live());
}
