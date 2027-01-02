#pragma once
// Мотель. Внешняя сверка игровых поз и камер на сетках P35H.
#include "../Source/Posadka35/PosadkaStarletStage.h"
#include "../Source/Posadka35/PosadkaRailGrip.h"
#include "../Source/Posadka35/PosadkaBronze.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "WardExport.h"
#include "../Source/Posadka35/PosadkaSteeringGrip.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace StarletReview
{
namespace S=PosadkaStarlet;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
inline void Prop(const PosadkaStory::Handset::Mesh& M,const fs::path& File)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
}

struct Cast
{
    PosadkaRig::Model Writer,Pilot;
    PosadkaGait::Library Gait;
    Cast(const fs::path& Data,const fs::path& Friend)
    {
        Load(Gait,Data/"runtime/hero.gait");
        Load(Writer,Data/"runtime/hero.rig");
        Load(Pilot,Friend/"runtime/utug.rig");
        assert(!PosadkaUtug::IsWitness(Writer) && PosadkaPortrait::Fit(Writer) && PosadkaScalp::Fit(Writer));
        assert(PosadkaOral::Fit(Writer,false) && PosadkaUtug::IsWitness(Pilot) && PosadkaOral::Fit(Pilot,true));
    }
    void CounterClearance() const
    {
        using namespace PosadkaRig;
        S::Night N;
        N.Number=23;
        int Frames=0;
        for (int Hz:{30,60,120}) for (auto Shot:{S::Step::Desk,S::Step::Wire,S::Step::Wrap,S::Step::Key})
        {
            N.Cut(Shot);
            N.Held=0.;
            for (int I=0;I<Hz*2;++I)
            {
                N.T=double(I)/Hz;
                N.Clock=N.T+.83;
                if (Shot==S::Step::Wire && N.InWindow()) N.Held=.5;
                Bones B{};
                S::Pose(N,true,Gait,Pilot,B.data());
                // Верх стойки Z=105.012. Ближняя к рукаву кромка X=-32.
                for (const auto& V:Pilot.Parts[Body].Rest)
                {
                    if (V.P.Y<.58f || V.P.Y>1.48f) continue;
                    const auto P=Bone(B.data(),V).Point(V.P).UE(100);
                    assert(S::Counter.X+P.X< -32.f || P.Z>=105.02f);
                }
                ++Frames;
            }
        }
        std::fprintf(stderr,"StarletCast: %d counter clearance poses\n",Frames);
    }
    float Gap(const S::Night& N) const
    {
        using namespace PosadkaRig;
        if (N.Now!=S::Step::Wire && N.Now!=S::Step::Key && N.Now!=S::Step::Unzip) return -1.f;
        const bool Switch=N.Now==S::Step::Wire;
        const bool Zipper=N.Now==S::Step::Unzip;
        if ((Switch && !N.Held) || (Zipper && (N.T<.25 || N.T>.99)) ||
            (N.Now==S::Step::Key && (N.T<.3 || N.T>.78))) return -1.f;
        Bones B{};
        S::Pose(N,true,Gait,Pilot,B.data());
        const auto K=S::Position(N,Switch ? S::Torch:Zipper ? S::Slider:S::Tag).P;
        // Верхняя точка резины, язычка или брелока, без поправок постановки.
        const Vec Target=PosadkaFirst::Local(S::Partner(N),{float(K.X-(Switch ? 3.36:0.)),
            float(K.Y+(Zipper ? 2.53:0.)),float(K.Z+(Switch ? 6.03:Zipper ? .95:1.02))});
        float Best=1.f;
        for (const auto& V:Pilot.Parts[Body].Rest)
        {
            if (V.P.X<.10f || V.P.Y>.76f || V.P.Y<.59f) continue;
            const auto P=Bone(B.data(),V).Point(V.P);
            Best=std::min(Best,(P+Target*(-1)).Size2());
        }
        return std::sqrt(Best)*1000.f;
    }
    void Place(const S::Night& N,bool Friend,const fs::path& Folder) const
    {
        Bones B{};
        const auto& Rig=Friend ? Pilot:Writer;
        if (N.Number==73) assert(!Friend && !S::ShowPartner(N) && S::ShowWriter(N));
        if (N.Number==72 || N.Number==74) assert(Friend && S::ShowPartner(N) && !S::ShowWriter(N));
        const auto Cue=S::Face(N,Friend);
        const float Blink=S::Pose(N,Friend,Gait,Rig,B.data());
        const float Closed=Cue.Lids(Blink);
        for (float F:B) assert(std::isfinite(F));
        assert(Closed>=0.f && Closed<=1.0001f && (N.Number==93 && N.Summit.LastScene() ? Cue.Smile>=0.f && Cue.Smile<=(N.Summit.AtYears() ? .88f:N.Summit.AtShore() ? .18f:.065f):N.Number==91 || N.Number==90 || N.Number==89 || N.Number==88 || N.Number==34 || N.Number==36 || N.Number==37 || N.Number==38 || N.Number==39 || N.Number==40 || N.Number==41 || N.Number==42 || N.Number==44 || N.Number==45 || N.Number==48 || N.Number==49 || N.Number==51 || N.Number==52 || N.Number==59 || N.Number==60 || N.Number==62 || N.Number==63 || N.Number==71 || N.Number==70 || N.Number==69 || N.Number==68 || N.Number==67 || N.Number==66 || N.Number==65 || N.Number==64 || N.Number==57 || N.Number==56 || N.Number==55 || N.Number==54 ? Cue.Smile>=0.f && Cue.Smile<=1.f:Cue.Smile==0.f));
        const PosadkaRailGrip::Contact Rail(N.Summit,Friend,B.data());
        if (N.Number==37 && Friend && N.Warm.Now==PosadkaWarm::Phase::Watch && !Folder.empty())
        {
            const PosadkaSteeringGrip::Grip Hold(B.data(),0.f);
            WardSkin(Folder/"utug.bin",Rig,B,Cue,Closed,true,false,
                [&](const auto& V,auto& P,auto& Normal){Hold.Apply(V,P,&Normal);});
        }
        else if (!Folder.empty()) WardSkin(Folder/(Friend ? "utug.bin":"hero.bin"),Rig,B,Cue,Closed,Friend,false,
            [&](const auto& V,auto& P,auto& Normal)
            {
                if (N.Number==93 && Rail.Active) Rail.Apply(V,P,&Normal);
                if (N.Number==93 && N.Summit.AtYears())
                    PosadkaTwoYears::Grip(N.Summit.YearsTime(),Friend,B.data(),V,P,&Normal);
            });
    }
};

inline void Frame(const S::Night& N)
{
    const auto C=S::Camera(N);
    std::printf("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d",C.Eye.X,C.Eye.Y,C.Eye.Z,C.Target.X,C.Target.Y,C.Target.Z,
        C.Fov,int(C.Cut),int(!S::ShowWriter(N)));
    for (int I=0;I<S::PartCount(N);++I)
    {
        const auto P=S::Position(N,I);
        std::printf(",%d,%.6f,%.6f,%.6f,%.6f,%.6f",int(S::Visible(N,I)),P.P.X,P.P.Y,P.P.Z,P.Yaw,P.Pitch);
    }
    if (N.Number==45)
        for (int J=0;J<PosadkaSpare::CarParts;++J)
        {
            const auto P=PosadkaSpare::Car(J);
            std::printf(",1,%f,%f,%f,%f,0",P.X,P.Y,P.Z,P.Yaw);
        }
    if (N.Number==36 || N.Number==67)
        for (int J=0;J<PosadkaSpot::PartCount;++J)
        {
            const auto P=N.Number==67 ? PosadkaMeet::Car(N.Meet,J):PosadkaSpot::Car(N.Spot,J);
            std::printf(",1,%f,%f,%f,%f,0",P.X,P.Y,P.Z,P.Yaw);
        }
    for (const auto& P:{S::Writer(N),S::Partner(N)})
        std::printf(",%f,%f,%f,%f",P.X,P.Y,P.Z,P.Yaw);
    if (N.Number==37)
    {
        const auto P=PosadkaWarm::Guest;
        std::printf(",%f,%f,%f,%f",P.X,P.Y,P.Z,P.Yaw);
    }
    int I=0;
    for (const auto& L:S::Lights(N))
    {
        const auto P=S::LightPosition(N,I);
        const double F=L.Lobby!=N.Lobby()?0.:S::Output(N,I);
        std::printf(",%f,%f,%f,%f,%f,%f,%f",P.X,P.Y,P.Z,L.R,L.G,L.B,F);
        ++I;
    }
    std::puts("");
}
}
