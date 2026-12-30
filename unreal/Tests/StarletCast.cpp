// Мотель. Внешняя сверка игровых поз и камер на сетках P35H.
#include "../Source/Posadka35/PosadkaStarletStage.h"
#include "../Source/Posadka35/PosadkaBronze.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "WardExport.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace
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
void Prop(const PosadkaStory::Handset::Mesh& M,const fs::path& File)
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
        const auto Cue=S::Face(N,Friend);
        const float Blink=S::Pose(N,Friend,Gait,Rig,B.data());
        const float Closed=Cue.Lids(Blink);
        for (float F:B) assert(std::isfinite(F));
        assert(Closed>=0.f && Closed<=1.0001f && Cue.Smile==0.f);
        if (!Folder.empty()) WardSkin(Folder/(Friend ? "utug.bin":"hero.bin"),Rig,B,Cue,Closed,Friend,false);
    }
};

void Frame(const S::Night& N)
{
    const auto C=S::Camera(N);
    std::printf("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d",C.Eye.X,C.Eye.Y,C.Eye.Z,C.Target.X,C.Target.Y,C.Target.Z,
        C.Fov,int(C.Cut),int(N.Lobby()));
    for (int I=0;I<S::Parts;++I)
    {
        const auto P=S::Position(N,I);
        std::printf(",%d,%.6f,%.6f,%.6f,%.6f,%.6f",int(S::Visible(N,I)),P.P.X,P.P.Y,P.P.Z,P.Yaw,P.Pitch);
    }
    for (const auto& P:{S::Patient,S::Partner(N)})
        std::printf(",%f,%f,%f,%f",P.X,P.Y,P.Z,P.Yaw);
    int I=0;
    for (const auto& L:S::Lamps)
    {
        const double F=L.Lobby!=N.Lobby()?0.:S::Output(N,I);
        std::printf(",%f,%f,%f,%f,%f,%f,%f",L.P.X,L.P.Y,L.P.Z,L.R,L.G,L.B,F);
        ++I;
    }
    std::puts("");
}
struct Take
{
    PosadkaChapters::Reading Book{};
    S::Night N;
    Take()
    {
        Book.Page=23;
        Book.WestPass=15;
        Book.Choice[18]=2;Book.Choice[21]=1;Book.Choice[22]=3;
        N.Begin(Book);
    }
    void Next(int I,int Hz)
    {
        // Общая сетка ввода на 30, 60 и 120 Гц.
        const int F=I*(120/Hz);
        if (F==1020)
        {
            assert(N.Ready() && N.Choice==2 && Book.Record(N.Choice,true));
            N.Begin(Book);
            assert(N.Voice && N.Carry);
        }
        const int Pick=(F==100 || F==1500) ? 2:(F==1280 || F==1740) ? 1:0;
        const bool Press=F==180 || F==400 || F==1100 || F==1460 || F==1680;
        N.Advance(1./Hz,{Pick,Press,F>=180 && F<=264});
    }
};
}
int main(int argc,char** argv)
{
    if (argc!=3 && argc!=5) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==5)
    {
        const fs::path Out=argv[3];
        const double T=std::atof(argv[4]);
        if (T<0.)
        {
            Prop(PosadkaRiver::Props::Satchel(false),Out/"satchel.p35");
            Prop(S::Find::Slider(),Out/"slider.p35");
            return 0;
        }
        Take V;
        for (int I=0;I<std::lround(T*120);++I) V.Next(I,120);
        if (!V.N.Lobby()) Actors.Place(V.N,false,Out);
        Actors.Place(V.N,true,Out);
        Frame(V.N);
        return 0;
    }
    std::puts("hz,time,page,step,cut,choice,seen,power,tsarev_jaw,utug_jaw,pad_gap_mm");
    Actors.CounterClearance();
    S::Night Check[30*19];
    int Frames=0,Touches=0;
    float MaxGap=0.f;
    for (int Hz:{30,60,120})
    {
        Take V;
        const auto& N=V.N;
        for (int I=0;I<19*Hz;++I)
        {
            Actors.Place(N,true,{});
            if (!N.Lobby()) Actors.Place(N,false,{});
            const auto A=S::Face(N,true),B=S::Face(N,false);
            assert(!A.Jaw || !B.Jaw);
            ++Frames;
            if (I%(Hz/30)==0)
            {
                auto& C=Check[I/(Hz/30)];
                if (Hz==30) C=N;
                assert(C.Now==N.Now && C.Seen==N.Seen && C.Choice==N.Choice && C.T==N.T &&
                    S::Power(C)==S::Power(N) && S::Camera(C).Cut==S::Camera(N).Cut);
            }
            const float Distance=Actors.Gap(N);
            if (Distance>=0.f)
            {
                assert(Distance<2.f);
                MaxGap=std::max(MaxGap,Distance);
                ++Touches;
            }
            if (I%(Hz/10)==0)
                std::printf("%d,%.2f,%d,%d,%d,%d,%d,%.4f,%.5f,%.5f,%.3f\n",Hz,double(I)/Hz,N.Number,int(N.Now),
                    int(S::Camera(N).Cut),N.Choice,N.Seen,S::Power(N),B.Jaw,A.Jaw,Distance);
            V.Next(I,Hz);
        }
        assert(N.Ready() && N.First==1 && N.Seen==3 && N.Choice==1 && N.Number==24);
    }
    assert(Touches>360);
    std::fprintf(stderr,"StarletCast: %d contacts within %.3f mm of props\n",Touches,MaxGap);
    std::fprintf(stderr,"StarletCast: %d frames on P35H, 19 s at 30/60/120 Hz\n",Frames);
}
