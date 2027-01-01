// №89. LandingStride <PosadkaData> <UtugBake>. Реальная сетка P35H.
// У каждой подошвы следим за одной и той же вершиной, а не за сменой
// самой нижней точки при перекате. Скорость в плоскости настила, см/с.
#include "../Source/Posadka35/PosadkaLandingStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaLanding;
using namespace PosadkaRig;

template<class T> void Read(T& O,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && O.Load(Data.data(),Data.size()));
}

const Vertex& Sole(const Model& Rig,float Side)
{
    const Vertex* Best=nullptr;
    float Distance=.04f;
    for (const auto& V:Rig.Parts[Body].Rest)
    {
        const float D=std::abs(V.P.X-.095f*Side)+std::abs(V.P.Z);
        if (D<Distance && V.P.Y<.004f) { Distance=D;Best=&V; }
    }
    assert(Best);
    return *Best;
}

Vec World(const Mark& M,Vec P)
{
    const auto Q=P.UE(100);
    const double C=std::cos(M.Yaw*Rad),S=std::sin(M.Yaw*Rad);
    return {float(M.X+Q.X*C-Q.Y*S),float(M.Y+Q.X*S+Q.Y*C),Q.Z};
}

struct Metrics
{
    int Contacts=0;
    double Slip=0,AnklePeak=0;
    Vec Last[2]{},Joint[2]{};
    void Frame(const Vertex* const* Feet,const Take& V,const float* Bones,int FrameNo,int Hz)
    {
        const auto M=Where(V,true);
        for (int I=0;I<2;++I)
        {
            const auto& Shoe=*Feet[I];
            const auto P=World(M,Bone(Bones,Shoe).Point(Shoe.P));
            const auto Ankle=World(M,PosadkaFirst::Get(Bones,I ? 19:15).Point({I ? -.095f:.095f,.08f,0}));
            assert(std::isfinite(P.Z) && P.Z>-.01f);
            if (FrameNo)
            {
                if (P.Z<=.8f && Last[I].Z<=.8f)
                {
                    ++Contacts;
                    Slip+=std::hypot(P.X-Last[I].X,P.Y-Last[I].Y);
                }
                const auto Delta=Ankle+Joint[I]*(-1);
                AnklePeak=std::max(AnklePeak,Hz*std::sqrt(double(Delta.Size2())));
            }
            Last[I]=P;Joint[I]=Ankle;
        }
    }
    double Mean(int Hz) const {assert(Contacts>0);return Slip*Hz/Contacts;}
};

// Контрольная версия 9e05a6d. Для ног достаточно ключей P35G и опоры,
// взгляд, поворот плеч и руки на позу ниже таза не влияют.
void Before(const Take& V,const PosadkaGait::Library& Gait,const Model& Rig,float* Bones)
{
    const double A=Approach(V);
    const double W=V.Now==Phase::Trail ? std::min(1.,std::abs(V.Speed)/.91):
        V.Now==Phase::Found ? std::min(1.,std::abs(V.AtStop-Cargo)*1.93)*Window(V.T,0.,.19,.46,.7):
        std::min(1.,6.2*A*(1.-A));
    Gait.Sample(float(V.Clock),float((Progress(V)+1.91*A)/1.39),float(W),0,0,0,2,Bones);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    Model Rig,Author;
    Read(Author,std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Rig,std::filesystem::path(argv[2])/"runtime/utug.rig");
    const Vertex* Feet[]={&Sole(Rig,1.f),&Sole(Rig,-1.f)};
    std::puts("hz,path,frames,old_contacts,new_contacts,old_slip_cm_s,new_slip_cm_s,old_ankle_peak_cm_s,new_ankle_peak_cm_s");
    for (int Hz:{30,60,120})
    {
        for (double At:{Cargo-Margin,Cargo,Cargo+Margin}) for (double Speed:{-.25,0.,.25})
        {
            Take V{};
            V.Now=Phase::Trail; V.Metres=At; V.Speed=Speed;
            assert(V.AtCargo() && Footfall(V).Weight==0);
            V.Advance(1./Hz,0,true);
            assert(V.Now==Phase::Found && Footfall(V).Weight==0 && V.AtStop==At);
        }
        for (int Pick:{1,2,3})
        {
            Take V{};
            V.Pick=Pick; V.Now=Phase::Pull;
            for (int I=0;I<=15*Hz;++I)
            {
                assert(Footfall(V).Weight==0);
                V.Advance(1./Hz,0,false);
            }
            assert(V.Now==Phase::Review);
        }
        // От первого ненулевого веса приседа лодыжки должны продолжить
        // предыдущую траекторию. Голени решаются для обоих персонажей.
        for (bool Friend:{false,true})
        {
            Take V{};
            V.Now=Phase::Pull; V.Pick=3;
            const Model& ActorRig=Friend ? Rig:Author;
            Vec Previous[2]{};
            const double Onset=Friend ? 8.68:7.91;
            for (int I=-1;I<=Hz;++I)
            {
                V.T=Onset+I/double(Hz);
                V.Clock=43.5+V.T;
                float B[27*12]{};
                Pose(V,Friend,Gait,ActorRig,B);
                for (int J=0;J<2;++J)
                {
                    const auto A=PosadkaFirst::Get(B,J ? 19:15).Point({J ? -.095f:.095f,.08f,0});
                    if (I>=0) assert(std::sqrt((A+Previous[J]*(-1)).Size2())*Hz<.35f);
                    Previous[J]=A;
                }
            }
        }
        struct Path {const char* Id; Phase Start; double At; int Seconds,Digit;};
        for (const auto R:{
            Path{"steady",Phase::Trail,2.,2,1},Path{"forward",Phase::Trail,0.,7,1},
            Path{"back",Phase::Trail,Reach,7,2},Path{"reverse",Phase::Trail,0.,7,3},
            Path{"near",Phase::Found,Cargo-Margin,1,0},Path{"far",Phase::Found,Cargo+Margin,1,0},
            Path{"short",Phase::Found,Cargo-.10,1,0},Path{"diagonal",Phase::Distress,Cargo,3,0}})
        {
            Take V{};
            V.Now=R.Start;
            V.Metres=V.AtStop=R.At;
            if (R.Seconds==2) V.Speed=Walk;
            Metrics Old,Now;
            const int N=R.Seconds*Hz;
            for (int I=0;I<=N;++I)
            {
                const int Digit=R.Digit!=3 ? R.Digit:I<=2*Hz ? 1:I<=4*Hz ? 2:0;
                if (I) V.Advance(1./Hz,Digit,false);
                const Footfall Step(V);
                assert(Step.Weight>=0 && Step.Weight<=1);
                float B[27*12]{};
                Before(V,Gait,Rig,B);
                Old.Frame(Feet,V,B,I,Hz);
                Pose(V,true,Gait,Rig,B);
                for (float F:B) assert(std::isfinite(F));
                Now.Frame(Feet,V,B,I,Hz);
            }
            std::printf("%d,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f\n",Hz,R.Id,N+1,Old.Contacts,Now.Contacts,
                        Old.Mean(Hz),Now.Mean(Hz),Old.AnklePeak,Now.AnklePeak);
            assert(Now.Mean(Hz)<16. && Now.Mean(Hz)<Old.Mean(Hz));
            assert(Now.AnklePeak<Old.AnklePeak);
            if (R.Seconds==2 || R.Seconds==3 || (R.Start==Phase::Found && std::abs(R.At-Cargo)>.6))
                assert(Now.Mean(Hz)<Old.Mean(Hz)*.60);
            if (R.Seconds==7 && R.Digit!=3)
                assert(Now.AnklePeak<Old.AnklePeak*.55);
        }
    }
}
